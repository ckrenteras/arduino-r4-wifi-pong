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
#include "watchdog.h"
#include "sound.h"
#include "host.h"
#ifdef TESTING
#include "tests.h"
#endif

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
int lastDrawnState = -1;
int lastDrawnWiFiMode = -1;  // -1 = never, 0 = local, 1 = wifi
int lastDrawnSpeedMode = -1; // -1 = never, 0 = slow, 1 = medium, 2 = fast
bool hostWon = 0;
bool drawFull = true;

int win = 7; // TODO: let user change this

// DIAGNOSTICS
unsigned long fpsWindowStart = 0;
uint32_t frameCount = 0;
unsigned long totalPollMs = 0;
unsigned long totalDrawMs = 0;
unsigned long totalSendMs = 0;
unsigned long maxFrameMs = 0;

// for pause
int beforeReconnect = -1;
int beforePause = -1;

static void broadcastIfConnected(bool paddleHitThisFrame)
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
  pkt.soundEvent = static_cast<uint8_t>(paddleHitThisFrame ? SOUND_PADDLE : SOUND_NONE);
  pkt.hostWon = static_cast<uint8_t>(hostWon);
  pkt.drawFull = static_cast<uint8_t>(drawFull);

  sendHostState(udp, pkt);
}
#ifndef TESTING
void setup()
{
  Serial.begin(115200);

  initSound();
  initWDT();
  petWDT();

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
#endif

void updateSM(HostInputs in)
{
  switch (currentState)
  {
  case INIT: // S0
    // t0-1
    drawModeSelect();
    resetGame();
    beforeReconnect = -1;
    beforePause = -1;
    lastDrawnWiFiMode = -1;
    lastDrawnSpeedMode = -1;
    // clientSound = SOUND_NONE;
    currentState = MODE_SELECT;
    break;

  case MODE_SELECT: // S1
    // Serial.println(in.p1Analog);
    //   state logic
    if (in.p1Analog > 2100)
    {
      inWiFiMode = false;
    }
    else if (in.p1Analog < 2000)
    {
      // Serial.println("here!");
      inWiFiMode = true;
    }
    // transitions out of state
    if (in.startJustPressed && inWiFiMode) // t1-2
    {
      clearScreen();
      drawText("Connecting...");
      currentState = WAIT_CONNECT;
      break;
    }

    else if (in.startJustPressed && !inWiFiMode) // 1-3
    {
      clearScreen();
      drawMenu();
      lastDrawnSpeedMode = -1;
      currentState = MENU;
      break;
    }

    else if ((lastDrawnWiFiMode != (int)inWiFiMode)) // 1-1
    {
      drawSelectedMode(inWiFiMode);
      lastDrawnWiFiMode = (int)inWiFiMode;
    }
    break;

  case WAIT_CONNECT: // S2
                     // state logic
    if (!hostNetworkStarted)
    {
      hostNetworkStarted = startHostNetwork(ssid, password, udp, UDP_PORT);
      if (hostNetworkStarted)
      {
        lastClientPause = 0;
        hostSeq = 0;
      }
    }

    // transitions out of state
    if (!hostNetworkStarted) // t2-1a
    {
      clearScreen();
      drawModeSelect();
      // indicate to user that connection failed?
      currentState = MODE_SELECT;
      break;
    }
    else if (in.gotClientPacket) // t2-3
    {
      clearScreen();
      drawMenu();
      Serial.println("client connected");
      lastDrawnSpeedMode = -1;
      currentState = MENU;
      break;
    }
    // let user press button to go back to MODE_SELECT
    else if (in.startJustPressed) // t2-1b
    {
      clearScreen();
      drawModeSelect();
      stopHostNetwork(udp);
      hostNetworkStarted = false;
      currentState = MODE_SELECT;
      break;
    }
    break;

  case MENU: // S3
    // state logic
    // 1365 = 4095 / 3
    if (in.p1Analog < 1365)
    {
      speedMode = 2;
    }
    else if (in.p1Analog < 2730)
    {
      speedMode = 1;
    }
    else
    {
      speedMode = 0;
    }

    if (inWiFiMode && in.clientTimedOut)
    { // t3-2
      clearScreen();
      drawText("Connecting...");
      currentState = WAIT_CONNECT;
      break;
    }

    else if (in.startJustPressed) // t3-4
    {
      clearScreen();
      drawScore(score1, score2);
      drawServe(paddle1Y, paddle2Y);
      prepServe();
      // startButtonReleased = false;
      // no need to debounce, we're leaving this state
      serveTimer = in.clock;
      currentState = SERVE;
      break;
    }

    else if (lastDrawnSpeedMode != speedMode) // t3-3
    {
      drawSelectedSpeed(speedMode);
      lastDrawnSpeedMode = (int)speedMode;
    }
    break;

  case SERVE:                            // S4
    if (inWiFiMode && in.clientTimedOut) // t4-9
    {
      clearScreen();
      drawText("Reconnecting...");
      beforeReconnect = SERVE;
      currentState = RECONNECTING;
      break;
    }

    else if (in.startJustPressed || in.clientPauseJustPressed) // t4-8
    {
      clearScreen();
      drawText("Paused");
      beforePause = SERVE;
      currentState = PAUSED;
      break;
    }

    else if (in.clock - serveTimer >= 2000) // 4-5
    {
      serveTimer = 0;
      drawFull = false;
      drawPlaying(score1, score2, paddle1Y, paddle2Y, ballX, ballY, drawFull);
      currentState = PLAYING;
      break;
    }
    else
    { // t4-4
      drawServe(paddle1Y, paddle2Y);
      break;
    }
    break;

  case PLAYING: // S5
    // state transitions
    if (inWiFiMode && in.clientTimedOut) // t5-9
    {
      clearScreen();
      drawText("Reconnecting...");
      beforeReconnect = PLAYING;
      currentState = RECONNECTING;
      break;
    }

    else if (in.startJustPressed || in.clientPauseJustPressed) // t5-8
    {
      clearScreen();
      drawText("Paused");
      beforePause = PLAYING;
      currentState = PAUSED;
      break;
    }

    else if (pointWinner != 0)
    {
      if (pointWinner == 1)
      { // t5-6a
        ++score1;
      }
      else
      { // t5-6b
        ++score2;
      }
      pointWinner = 0;
      drawScore(score1, score2);
      currentState = SCORE;
      break;
    }
    else
    { // t5-5
      drawFull = false;
      drawPlaying(score1, score2, paddle1Y, paddle2Y, ballX, ballY, drawFull);
      break;
    }
    break;

  case PAUSED:                           // S8
    if (inWiFiMode && in.clientTimedOut) // t8-9
    {
      clearScreen();
      drawText("Reconnecting...");
      beforeReconnect = PAUSED;
      currentState = RECONNECTING;
      break;
    }

    // no need to debounce
    if ((in.startJustPressed || in.clientPauseJustPressed))
    {
      if ((beforePause == PLAYING))
      { // t8-5
        clearScreen();
        drawFull = true;
        drawPlaying(score1, score2, paddle1Y, paddle2Y, ballX, ballY, drawFull);
        // pauseButtonReleased = false;
        currentState = PLAYING;
        break;
      }

      else if (beforePause == SERVE)
      { // t8-4
        clearScreen();
        drawScore(score1, score2);
        drawServe(paddle1Y, paddle2Y);
        serveTimer = in.clock;
        currentState = SERVE;
        break;
      }
    }
    break;

  case RECONNECTING: // S9
    if (in.gotClientPacket)
    {
      if (beforeReconnect == PAUSED)
      { // t9-8
        clearScreen();
        drawText("Paused");
        Serial.println("client reconnected");
        currentState = PAUSED;
        break;
      }
      else if (beforeReconnect == PLAYING)
      { // t9-5
        clearScreen();
        drawFull = true;
        drawPlaying(score1, score2, paddle1Y, paddle2Y, ballX, ballY, drawFull);
        currentState = PLAYING;
        break;
      }
      else if (beforeReconnect == SERVE)
      { // t9-4
        clearScreen();
        drawScore(score1, score2);
        drawServe(paddle1Y, paddle2Y);
        serveTimer = in.clock;
        currentState = SERVE;
        break;
      }
    }
    // let the host kill the game
    // TODO: trigger this on a timeout?
    else if (in.startJustPressed) // t9-1
    {
      clearScreen();
      stopHostNetwork(udp);
      hostNetworkStarted = false;
      resetGame();
      drawModeSelect();
      currentState = MODE_SELECT;
      break;
    }

    break;

  case SCORE:          // S6
    if (score1 >= win) // 6-7a
    {
      clearScreen();
      drawText("You won! (V) (;,,;) (V)");
      playSound(SOUND_WIN);
      // clientSound = SOUND_LOSE;
      hostWon = 1;
      currentState = GAME_OVER;
      break;
    }
    else if (score2 >= win) // 6-7b
    {
      clearScreen();
      drawText("You lose :(");
      playSound(SOUND_LOSE);
      // clientSound = SOUND_WIN;
      hostWon = 0;
      currentState = GAME_OVER;
      break;
    }
    else // 6-4
    {
      drawScore(score1, score2);
      drawServe(paddle1Y, paddle2Y);
      prepServe();
      serveTimer = in.clock;
      currentState = SERVE;
      break;
    }
    break;

  case GAME_OVER: // S7
    // clientSound = SOUND_NONE;
    if (in.startJustPressed) // 7-3
    {
      clearScreen();
      // startButtonReleased = false;
      drawMenu();
      resetGame();
      lastDrawnSpeedMode = -1;
      currentState = MENU;
      break;
    }
    break;
  }
}

#ifndef TESTING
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

    static int lastHandledHitCount = 0;
    int hits = paddleHitCount;
    bool paddleHitThisFrame = (hits != lastHandledHitCount);
    if (paddleHitThisFrame)
    {
      lastHandledHitCount = hits;
      playSound(SOUND_PADDLE);
    }

    static HostInputs in{};
    in.startJustPressed = startJustPressed;
    in.clientPauseJustPressed = clientPauseJustPressed;
    in.gotClientPacket = gotClientPacket;
    in.clientTimedOut = isClientTimedOut();
    in.p1Analog = p1Analog;
    in.clock = millis();
    updateSM(in);

    unsigned long tDrawEnd = millis();
    unsigned long tSendStart = millis();
    broadcastIfConnected(paddleHitThisFrame);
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
  petWDT();
}
#else
#define RUN(t)                                \
  do                                          \
  {                                           \
    bool ok = t();                            \
    Serial.print(#t);                         \
    Serial.println(ok ? ": PASS" : ": FAIL"); \
    allOk &= ok;                              \
  } while (0)
void setup()
{
  Serial.begin(115200);
  while (!Serial)
  {
  }
  bool allOk = true;
  RUN(test_0);
  RUN(test_1);
  RUN(test_2);
  RUN(test_3);
  RUN(test_4);
  RUN(test_5);
  RUN(test_6);
  RUN(test_7);
  RUN(test_8);
  RUN(test_9);
  RUN(test_10);
  RUN(test_11);
  RUN(test_12);
  RUN(test_13);
  RUN(test_14);
  RUN(test_15);
  RUN(test_16);
  RUN(test_17);
  RUN(test_18);
  RUN(test_19);
  RUN(test_20);
  RUN(test_21);
  RUN(test_22);
  RUN(test_23);
  RUN(test_24);
  RUN(test_25);
  RUN(test_26);
  RUN(test_27);
  RUN(test_28);
  RUN(test_29);
  RUN(test_30);
  RUN(test_31);
  RUN(test_32);
  RUN(test_33);
  RUN(test_34);
  RUN(test_35);
  RUN(test_36);
  RUN(test_37);
  RUN(test_38);
  RUN(test_39);
  RUN(test_40);
  RUN(test_41);
  RUN(test_42);
  RUN(test_43);
  RUN(test_44);
  RUN(test_sequence_1);
  RUN(test_sequence_2);
  RUN(test_sequence_3);
  Serial.println(allOk ? "ALL PASSED" : "SOME FAILED");
}
void loop() {}
#endif