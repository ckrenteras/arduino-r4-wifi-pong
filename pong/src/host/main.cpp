#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <FspTimer.h>
#include "physics.h"
#include "display.h"
#include "secrets.h"
#include "wifi.h"

constexpr int START_BTN = 2;
// constexpr int PAUSE_BTN = 3;
constexpr int AUDIO_PIN = A0;
// pins 11 and 13 are reserved for the display!

FspTimer physicsTimer;

WiFiUDP udp;
const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;
int num_host_attempts;

volatile GameState currentState = INIT;
volatile bool inWiFiMode = false;

unsigned long lastDrawnFrame, serveTimer;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS
bool lastStartState = HIGH;
// bool lastPauseState = HIGH;

bool hostNetworkStarted = false;
uint8_t lastClientPause = 0;
uint16_t hostSeq = 0;

// from display
static int lastDrawnState = -1;
static int lastDrawnWiFiMode = -1;  // -1 = never, 0 = local, 1 = wifi
static int lastDrawnSpeedMode = -1; // -1 = never, 0 = slow, 1 = medium, 2 = fast
static bool hostWon = 0;
static bool clear = 0;

int win = 11; // TODO: let user change this

// DIAGNOSTICS
unsigned long fpsWindowStart = 0;
uint32_t frameCount = 0;
unsigned long totalPollMs = 0;
unsigned long totalDrawMs = 0;
unsigned long totalSendMs = 0;
unsigned long maxFrameMs = 0;

static void broadcastIfConnected()
{
  if (!inWiFiMode || currentState == WAIT_CONNECT || currentState == RECONNECTING || !isClientConnected())
  {
    return;
  }

  HostPacket pkt{};
  pkt.seq = ++hostSeq;
  pkt.state = static_cast<uint8_t>(currentState);
  pkt.speedMode = static_cast<uint8_t>(speedMode);
  pkt.score1 = static_cast<uint8_t>(score1);
  pkt.score2 = static_cast<uint8_t>(score2);
  pkt.paddle1Y = static_cast<uint8_t>(paddle1Y);
  pkt.paddle2Y = static_cast<uint8_t>(paddle2Y);
  pkt.ballX = static_cast<int16_t>(ballX);
  pkt.ballY = static_cast<int16_t>(ballY);
  pkt.soundEvent = 0; // change later
  pkt.hostWon_clear = static_cast<uint8_t>((hostWon << 1) | clear);

  sendHostState(udp, pkt);
}

void setup()
{
  Serial.begin(115200);
  initDisplay();
  pinMode(START_BTN, INPUT_PULLUP); // active-low!
  // pinMode(PAUSE_BTN, INPUT_PULLUP);
  analogWriteResolution(12);
  analogReadResolution(12);

  // timer config
  uint8_t timer_type = GPT_TIMER;
  int8_t timer_index = FspTimer::get_available_timer(timer_type);
  if (timer_index >= 0)
  {
    // 200 Hz targets a 5 ms physics engine
    physicsTimer.begin(TIMER_MODE_PERIODIC, timer_type, timer_index, 200.0f, 0.0f, updatePhysics);
    physicsTimer.setup_overflow_irq();
    physicsTimer.open();
    physicsTimer.start();
  }
  else
  {
    Serial.println("no hardware timers available");
  }
}

// TODO: DRAW THE SCREEN(?)
void loop()
{
  // gate the game loop to 30 FPS
  if (millis() - lastDrawnFrame >= FRAME_DELAY)
  {
    // change later if removing diagnostics
    unsigned long frameStart = millis();
    lastDrawnFrame = frameStart;

    bool currentStartState = digitalRead(START_BTN);
    // bool currentPauseState = digitalRead(PAUSE_BTN);

    bool startJustPressed = (lastStartState == HIGH && currentStartState == LOW);
    // bool pauseJustPressed = (lastPauseState == HIGH && currentPauseState == LOW);

    lastStartState = currentStartState;
    // lastPauseState = currentPauseState;

    bool clientPauseJustPressed = false;
    bool gotClientPacket = false;

    unsigned long tPollStart = millis();
    if (inWiFiMode && hostNetworkStarted)
    {
      ClientPacket clientPkt{};
      bool acceptAnySeq = (currentState == WAIT_CONNECT || currentState == RECONNECTING);
      gotClientPacket = pollClientPacket(udp, clientPkt, acceptAnySeq);
      if (gotClientPacket)
      {
        // probably unnecessary but defends against bad packets
        uint8_t clampedY = clientPkt.paddleY;
        if (clampedY < 0)
        {
          clampedY = 0;
        }

        if (clampedY > SCREEN_HEIGHT - PADDLE_HEIGHT)
        {
          clampedY = SCREEN_HEIGHT - PADDLE_HEIGHT;
        }

        paddle2Y = clampedY;

        clientPauseJustPressed = (lastClientPause == 0 && clientPkt.pauseBtn == 1);
        lastClientPause = clientPkt.pauseBtn;
      }
    }

    unsigned long tPollEnd = millis();
    unsigned long tDrawStart = millis();

    switch (currentState)
    {
    case INIT: // S0
      // 0-1
      resetGame();

      lastDrawnWiFiMode = -1;
      lastDrawnSpeedMode = -1;
      clear = 0;

      currentState = MODE_SELECT;
      break;

    case MODE_SELECT: // S1
      if (lastDrawnState != MODE_SELECT)
      {
        drawModeSelect();
        lastDrawnState = MODE_SELECT;
        lastDrawnWiFiMode = -1; // force draw the block below
      }

      if (lastDrawnWiFiMode != (int)inWiFiMode)
      {
        drawSelectedMode(inWiFiMode);
        lastDrawnWiFiMode = (int)inWiFiMode;
      }

      // Serial.println(p1Analog);
      if (p1Analog < 2000) // 1-1a
      {
        inWiFiMode = false;
      }
      else if (p1Analog > 2100) // 1-1b
      {
        inWiFiMode = true;
      }

      if (startJustPressed) // 1-2 or 1-3
      {
        clearScreen();
        clear = 1;
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        currentState = inWiFiMode ? WAIT_CONNECT : MENU; // this is kind of the guard for 1-2 vs. 1-3
                                                         // maybe worth splitting to separate cases
      }
      break;

    case WAIT_CONNECT: // S2
      drawText("Connecting...");

      if (!hostNetworkStarted)
      {
        if (startHostNetwork(ssid, password, udp, UDP_PORT))
        {
          hostNetworkStarted = true;
          lastClientPause = 0;
          hostSeq = 0;
        }
        else
        {
          clearScreen();
          clear = 1;
          // indicate to user that connection failed?
          currentState = MODE_SELECT;
          break;
        }
      }

      if (gotClientPacket)
      {
        clearScreen();
        clear = 1;
        Serial.println("client connected");
        currentState = MENU;
      }
      // let user press button to go back to MODE_SELECT
      else if (startJustPressed)
      {
        clearScreen();
        clear = 1;
        stopHostNetwork(udp);
        hostNetworkStarted = false;
        currentState = MODE_SELECT;
      }
      break;

    case MENU: // S3
      if (lastDrawnState != MENU)
      {
        drawMenu();
        lastDrawnState = MENU;
      }

      if (lastDrawnSpeedMode != speedMode)
      {
        drawSelectedSpeed(speedMode);
        lastDrawnSpeedMode = (int)speedMode;
      }

      // TODO: let user pick winning score
      // 1365 = 4095 / 3
      if (p1Analog < 1365)
      {
        speedMode = 0;
      }
      else if (p1Analog < 2730)
      {
        speedMode = 1;
      }
      else
      {
        speedMode = 2;
      }

      if (startJustPressed) // 3-4
      {
        clearScreen();
        clear = 1;
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        currentState = SERVE;
      }
      break;

    case SERVE: // S4
      drawServe(score1, score2, paddle1Y, paddle2Y);

      if (inWiFiMode && isClientTimedOut())
      {
        clearScreen();
        clear = 1;
        currentState = RECONNECTING;
        break;
      }

      if (serveTimer == 0)
      {
        serveTimer = millis();
        prepServe();
      }

      if (millis() - serveTimer >= 2000) // 4-5
      {
        serveTimer = 0;
        currentState = PLAYING;
      }

      // TODO: draw something (the playing screen i would think)
      break;

    case PLAYING: // S5
      if (inWiFiMode && isClientTimedOut())
      {
        clearScreen();
        clear = 1;
        currentState = RECONNECTING;
        break;
      }

      drawPlaying(paddle1Y, paddle2Y, ballX, ballY);

      if (startJustPressed || clientPauseJustPressed) // 5-8, CHANGE TO PAUSE IF THIS DOESNT WORK
      {
        clearScreen();
        clear = 1;
        // pauseButtonReleased = false;
        currentState = PAUSED;
        break;
      }

      if (pointWinner != 0)
      {
        if (pointWinner == 1)
        {
          ++score1;
        }
        else
        {
          ++score2;
        }
        pointWinner = 0;
        currentState = SCORE;
      }

      break;

    case PAUSED: // S8
      drawText("Paused");
      if (inWiFiMode && isClientTimedOut())
      {
        clearScreen();
        clear = 1;
        currentState = RECONNECTING;
        break;
      }

      // no need to debounce
      if (startJustPressed || clientPauseJustPressed) // 8-5, CHANGE TO PAUSE IF THIS DOESNT WORK
      {
        clearScreen();
        clear = 1;
        // pauseButtonReleased = false;
        currentState = PLAYING;
      }
      break;

    case RECONNECTING:
      drawText("Reconnecting...");

      if (gotClientPacket)
      {
        clearScreen();
        clear = 1;
        Serial.println("client reconnected");
        currentState = PAUSED;
      }
      // let the host kill the game
      // TODO: trigger this on a timeout?
      else if (startJustPressed)
      {
        clearScreen();
        clear = 1;
        stopHostNetwork(udp);
        hostNetworkStarted = false;
        resetGame();
        currentState = MODE_SELECT;
      }

      break;

    case SCORE:          // S6
      if (score1 >= win) // 6-7a
      {
        clearScreen();
        clear = 1;
        hostWon = 1;
        currentState = GAME_OVER;
        break;
      }
      else if (score2 >= win) // 6-7b
      {
        clearScreen();
        clear = 1;
        hostWon = 0;
        currentState = GAME_OVER;
        break;
      }
      else // 6-4
      {
        currentState = SERVE;
      }
      break;

    case GAME_OVER: // S7
      if (hostWon)
      {
        drawText("You won!");
      }
      else
      {
        drawText("You lost :(");
      }

      if (startJustPressed)
      {
        clearScreen();
        clear = 1;
        // startButtonReleased = false;
        resetGame();
        currentState = MENU;
      }
      break;
    }
    unsigned long tDrawEnd = millis();
    unsigned long tSendStart = millis();
    broadcastIfConnected();
    unsigned long tSendEnd = millis();

    unsigned long frameMs = tSendEnd - frameStart;
    totalPollMs += (tPollEnd - tPollStart);
    totalDrawMs += (tDrawEnd - tDrawStart);
    totalSendMs += (tSendEnd - tSendStart);
    if (frameMs > maxFrameMs)
    {
      maxFrameMs = frameMs;
    }
    ++frameCount;

    // Report once per second
    if (fpsWindowStart == 0)
    {
      fpsWindowStart = frameStart;
    }
    unsigned long windowElapsed = tSendEnd - fpsWindowStart;
    if (windowElapsed >= 1000)
    {
      float fps = (frameCount * 1000.0f) / windowElapsed;
      Serial.print("FPS: ");
      Serial.print(fps, 1);
      Serial.print(" | avg(ms) poll=");
      Serial.print(totalPollMs / frameCount);
      Serial.print(" draw=");
      Serial.print(totalDrawMs / frameCount);
      Serial.print(" send=");
      Serial.print(totalSendMs / frameCount);
      Serial.print(" | maxFrame=");
      Serial.print(maxFrameMs);
      Serial.println(" ms");

      fpsWindowStart = tSendEnd;
      frameCount = 0;
      totalPollMs = 0;
      totalDrawMs = 0;
      totalSendMs = 0;
      maxFrameMs = 0;
    }
  }
}