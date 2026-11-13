#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <FspTimer.h>
#include "physics.h"

constexpr int CHIP_SELECT = 10;
constexpr int RST = 9;
constexpr int COMMAND = 8; // what does this one do?
constexpr int START_BTN = 2;
constexpr int PAUSE_BTN = 3;
constexpr int AUDIO_PIN = A0;
// pins 11 and 13 are reserved for the display!

Adafruit_ST7735 screen = Adafruit_ST7735(CHIP_SELECT, COMMAND, RST);
WiFiUDP udp;
FspTimer physicsTimer;
unsigned int port = 2390;

volatile GameState currentState = INIT;

unsigned long lastDrawnFrame, serveTimer;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS
bool lastStartState = HIGH;
bool lastPauseState = HIGH;

int win = 11; // TODO: let user change this

void setup()
{
  Serial.begin(115200);
  screen.initR(INITR_BLACKTAB); // is this right?
  screen.setRotation(1);        // landscape mode
  screen.fillScreen(ST77XX_BLACK);
  pinMode(START_BTN, INPUT_PULLUP); // active-low!
  pinMode(PAUSE_BTN, INPUT_PULLUP);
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
    bool currentPauseState = digitalRead(PAUSE_BTN);

    bool startJustPressed = (lastStartState == HIGH && currentStartState == LOW);
    bool pauseJustPressed = (lastPauseState == HIGH && currentPauseState == LOW);

    lastStartState = currentStartState;
    lastPauseState = currentPauseState;

    switch (currentState)
    {
    case INIT:
      resetGame();
      currentState = MODE_SELECT;
      break;

    case MODE_SELECT:
      if (p1Analog < 2000)
      {
        inWiFiMode = false;
        // TODO: draw local selected
      }
      else if (p1Analog > 2100)
      {
        inWiFiMode = true;
        // TODO: draw wifi selected
      }

      if (startJustPressed)
      {
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        if (inWiFiMode)
        {
          currentState = WAIT_CONNECT;
        }
        else
        {
          currentState = MENU;
        }
      }
      break;

    case WAIT_CONNECT:
      // TODO
      break;

    case MENU:
      // TODO: let user pick winning score
      // 1365 = 4095 / 3
      if (p1Analog < 1365)
      {
        speedMode = 0;
        // TODO: draw slow mode
      }
      else if (p1Analog < 2730)
      {
        speedMode = 1;
        // TODO: draw medium mode
      }
      else
      {
        speedMode = 2;
        // TODO: draw fast mode
      }

      if (startJustPressed)
      {
        // startButtonReleased = false;
        // no need to debounce, we're leaving this state
        currentState = SERVE;
      }
      break;

    case SERVE:
      if (serveTimer == 0)
      {
        serveTimer = millis();
        prepServe();
      }

      if (millis() - serveTimer >= 2000)
      {
        serveTimer = 0;
        currentState = PLAYING;
      }

      // TODO: draw something (the playing screen i would think)
      break;

    case PLAYING:
      // TODO: add some "weight" to the paddle so you can't just put it wherever you want?
      paddle1Y = map(p1Analog, 0, 4095, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);
      if (!inWiFiMode)
      {
        paddle2Y = map(p2Analog, 0, 4095, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);
      }

      if (pauseJustPressed)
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

      // TODO: draw the game screen
      break;

    case PAUSED:
      // no need to debounce
      if (pauseJustPressed)
      {
        // pauseButtonReleased = false;
        currentState = PLAYING;
      }
      break;

    case SCORE:
      if (score1 >= win)
      {
        // TODO: display player 1 win
        currentState = GAME_OVER;
        break;
      }
      else if (score2 >= win)
      {
        // TODO: display player 2 win
        currentState = GAME_OVER;
        break;
      }
      else
      {
        currentState = SERVE;
      }
      break;

    case GAME_OVER:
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