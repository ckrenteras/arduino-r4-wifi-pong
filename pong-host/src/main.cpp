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
unsigned int port = 2390;
const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;
int num_host_attempts;

volatile GameState currentState = INIT;
volatile bool inWiFiMode = false;

unsigned long lastDrawnFrame, serveTimer;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS
bool lastStartState = HIGH;
// bool lastPauseState = HIGH;

int win = 11; // TODO: let user change this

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

// TODO: DRAW THE SCREEN
void loop()
{
  // gate the game loop to 30 FPS
  if (millis() - lastDrawnFrame >= FRAME_DELAY)
  {
    lastDrawnFrame = millis();

    bool currentStartState = digitalRead(START_BTN);
    // bool currentPauseState = digitalRead(PAUSE_BTN);

    bool startJustPressed = (lastStartState == HIGH && currentStartState == LOW);
    // bool pauseJustPressed = (lastPauseState == HIGH && currentPauseState == LOW);

    lastStartState = currentStartState;
    // lastPauseState = currentPauseState;

    switch (currentState)
    {
    case INIT: // S0
      // 0-1
      // Serial.println("hi");
      resetGame();
      resetMenuDrawStates();
      currentState = MODE_SELECT;
      break;

    case MODE_SELECT: // S1
      drawModeSelect();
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
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        currentState = inWiFiMode ? WAIT_CONNECT : MENU; // this is kind of the guard for 1-2 vs. 1-3
                                                         // maybe worth splitting to separate cases
      }
      break;

    case WAIT_CONNECT: // S2
      if (startHostNetwork(ssid, password, udp, port))
      { // 2-3
        currentState = MENU;
      }
      else
      { // 2-1
        currentState = MODE_SELECT;
      }
      break;

    case MENU: // S3
      drawMenu();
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
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        currentState = SERVE;
      }
      break;

    case SERVE: // S4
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
      drawPlaying();

      if (startJustPressed) // 5-8, CHANGE TO PAUSE IF THIS DOENST WORK
      {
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
      // no need to debounce
      if (startJustPressed) // 8-5, CHANGE TO PAUSE IF THIS DOESNT WORK
      {
        // pauseButtonReleased = false;
        currentState = PLAYING;
      }
      break;

    case SCORE:          // S6
      if (score1 >= win) // 6-7a
      {
        // TODO: display player 1 win
        currentState = GAME_OVER;
        break;
      }
      else if (score2 >= win) // 6-7b
      {
        // TODO: display player 2 win
        currentState = GAME_OVER;
        break;
      }
      else // 6-4
      {
        currentState = SERVE;
      }
      break;

    case GAME_OVER: // S7
      // don't display anything, use whatever SCORE put on the display
      if (startJustPressed)
      {
        // startButtonReleased = false;
        resetGame();
        currentState = MENU;
      }
      break;
    }
  }
}

void initWifi()
{
  // TODO
}