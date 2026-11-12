#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <FspTimer.h>

constexpr int CHIP_SELECT = 10;
constexpr int RST = 9;
constexpr int COMMAND = 8; // what does this one do?
constexpr int P1_POT_PIN = A1;
constexpr int P2_POT_PIN = A2;
constexpr int START_BTN = 2;
constexpr int AUDIO_PIN = A0;

constexpr int PADDLE_WIDTH = 5;
constexpr int PADDLE_HEIGHT = 20;

// pins 11 and 13 are reserved for the display!

Adafruit_ST7735 screen = Adafruit_ST7735(CHIP_SELECT, COMMAND, RST);
WiFiUDP udp;
FspTimer physicsTimer;
unsigned int port = 2390;

enum GameState
{
  INIT = 0,
  MODE_SELECT = 1,
  WAIT_CONNECT = 2,
  MENU = 3,
  SERVE = 4,
  PLAYING = 5,
  SCORE = 6,
  GAME_OVER = 7,
  PAUSED = 8
};

GameState currentState = INIT;
GameState previousState = INIT; // so we can unpause

unsigned long lastDrawnFrame = 0;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS

volatile int p1Analog, p2Analog;
volatile bool isWiFiMode = false;

volatile int score1, score2;
volatile float ballX, ballY, ballXVelocity, ballYVelocity; // center of the ball
volatile int paddle1Y, paddle2Y;                           // top-left of the paddles

int speedMode = 0; // 0 = slow, 1 = medium, 2 = fast
// are these reasonable values? test on the display
constexpr float START_SPEED_X[3] = {2.0, 3.5, 5.0};
constexpr float START_SPEED_Y[3] = {1.0, 1.75, 2.5};

void prepServe();
void resetGame();

void setup()
{
  Serial.begin(115200);
  screen.initR(INITR_BLACKTAB); // is this right?
  screen.setRotation(1);        // landscape mode
  screen.fillScreen(ST77XX_BLACK);
  pinMode(START_BTN, INPUT_PULLUP); // active-low!
  analogWriteResolution(12);
  lastDrawnFrame = millis() - FRAME_DELAY; // loop isn't idle for the first 33 millis

  // timer config
  uint8_t timer_type = GPT_TIMER; // standard GPT_TIMER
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

void loop()
{
  switch (currentState)
  {
  case INIT:
    resetGame();
    currentState = MODE_SELECT;
    break;
  case MODE_SELECT:
    break;
  case WAIT_CONNECT:
    break;
  case MENU:
    break;
  case SERVE:
    break;
  case PLAYING:
    break;
  case PAUSED:
    break;
  case SCORE:
    break;
  case GAME_OVER:
    break;
  }
}

void initWifi()
{
  // TODO
}

void resetGame()
{
  score1 = 0;
  score2 = 0;
  paddle1Y = 128 / 2 - PADDLE_HEIGHT;
  paddle2Y = 128 / 2 - PADDLE_HEIGHT;
  prepServe();
}

void prepServe()
{
  // are these the middle of the screen? is (0,0) the top-left corner?
  ballX = 80;
  ballY = 64;
  ballXVelocity = START_SPEED_X[speedMode];
  ballYVelocity = START_SPEED_Y[speedMode];
}

// triggered arbitrarily often by an ISR; it is fine that this hijacks game loop execution since it takes negligible time to execute
void updatePhysics(timer_callback_args_t *arg)
{
  p1Analog = analogRead(P1_POT_PIN);
  if (!isWiFiMode)
  {
    p2Analog = analogRead(P2_POT_PIN);
  }

  if (currentState == PLAYING)
  {
    // move ball, check collisions, etc.
  }
}