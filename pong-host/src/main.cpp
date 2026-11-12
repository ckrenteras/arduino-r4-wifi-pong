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
constexpr int PAUSE_BTN = 3;
constexpr int AUDIO_PIN = A0;

constexpr int PADDLE_WIDTH = 5;
constexpr int PADDLE_HEIGHT = 20;
constexpr int SCREEN_WIDTH = 160;
constexpr int SCREEN_HEIGHT = 128;
constexpr int BALL_SIZE = 4;
constexpr int PADDLE_X_OFFSET = 10;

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

unsigned long lastDrawnFrame, serveTimer;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS
bool startButtonReleased, pauseButtonReleased = true;

volatile int p1Analog, p2Analog;
volatile bool inWiFiMode = false;

volatile int score1, score2, pointWinner;
volatile float ballX, ballY, ballXVelocity, ballYVelocity; // top-left of the square ball
volatile int paddle1Y, paddle2Y;                           // top-left of the paddles

volatile int rallyCount;
volatile float currentSpeed, currentMaxY;

int win = 11;      // TODO: let user change this
int speedMode = 0; // 0 = slow, 1 = medium, 2 = fast
// are these reasonable values? test on the display
constexpr float START_SPEED[3] = {1.5f, 2.5f, 4.0f};

void prepServe();
void resetGame();
void updatePhysics(timer_callback_args_t *arg);
void checkCollisions();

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

    if (digitalRead(START_BTN) == HIGH)
    {
      startButtonReleased = true;
    }
    if (digitalRead(PAUSE_BTN) == HIGH)
    {
      pauseButtonReleased = true;
    }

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

      if (startButtonReleased && digitalRead(START_BTN) == LOW)
      {
        startButtonReleased = false;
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

      if (startButtonReleased && digitalRead(START_BTN) == LOW)
      {
        startButtonReleased = false;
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

      if (pauseButtonReleased && digitalRead(PAUSE_BTN) == LOW)
      {
        pauseButtonReleased = false;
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
      if (pauseButtonReleased && digitalRead(PAUSE_BTN) == LOW)
      {
        pauseButtonReleased = false;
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

      if (startButtonReleased && digitalRead(START_BTN) == LOW)
      {
        startButtonReleased = false;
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

void resetGame()
{
  score1 = 0;
  score2 = 0;
  paddle1Y = 128 / 2 - PADDLE_HEIGHT / 2;
  paddle2Y = 128 / 2 - PADDLE_HEIGHT / 2;
  prepServe();
}

void prepServe()
{
  // are these the middle of the screen? is (0,0) the top-left corner?
  ballX = SCREEN_WIDTH / 2 - BALL_SIZE / 2;
  ballY = SCREEN_HEIGHT / 2 - BALL_SIZE / 2;
  currentSpeed = START_SPEED[speedMode];
  currentMaxY = currentSpeed * 0.8f;
  ballXVelocity = currentSpeed;
  ballYVelocity = 0.0f;
  pointWinner = 0;
  rallyCount = 0;
}

// triggered arbitrarily often by an ISR; it is fine that this hijacks game loop execution since it takes negligible time to execute
void updatePhysics(timer_callback_args_t *arg)
{
  p1Analog = analogRead(P1_POT_PIN);
  if (!inWiFiMode)
  {
    p2Analog = analogRead(P2_POT_PIN);
  }

  if (currentState == PLAYING)
  {
    ballX += ballXVelocity;
    ballY += ballYVelocity;
    checkCollisions();
  }
}

// xDir is -1.0 or 1.0
// inline so that we eliminate function call overhead
inline void processPaddleHit(float hitPaddleY, float xDir)
{
  ++rallyCount;
  // confirm 7.0 pixels per 5ms is the velocity limit?
  if (((rallyCount & 0b11) == 0) && currentSpeed < 7.0f)
  {
    // good increment?
    currentSpeed += 0.5f;
    currentMaxY += 0.4f; // always 4/5ths of currentSpeed
  }

  // relative hit position ranges from -1 at the top edge to 1 at the bottom edge
  // must these be floats? is that slow?
  float paddleCenter = hitPaddleY + PADDLE_HEIGHT / 2.0f;
  float ballCenter = ballY + BALL_SIZE / 2.0f;
  float relativeHit = (ballCenter - paddleCenter) / (PADDLE_HEIGHT / 2.0f);

  // clamp for corner cases
  if (relativeHit > 1.0f)
  {
    relativeHit = 1.0f;
  }
  if (relativeHit < -1.0f)
  {
    relativeHit = -1.0f;
  }

  // simulate a curved paddle
  float curvedHit = relativeHit * relativeHit;
  if (relativeHit < 0.0f)
  {
    curvedHit = -curvedHit;
  }

  float newYVelocity = curvedHit * currentMaxY;
  if (newYVelocity == 0.0f)
  {
    newYVelocity = ballYVelocity * 0.25f;
  }
  ballYVelocity = newYVelocity;

  // calculate x velocity with Pythagorean theorem; this is fast because
  // our hardware has an FPU
  ballXVelocity = xDir * sqrtf((currentSpeed * currentSpeed) - (ballYVelocity * ballYVelocity));
}

void checkCollisions()
{
  // top and bottom walls
  if (ballY <= 0)
  {
    ballY = 0;
    ballYVelocity = -ballYVelocity;
  }
  else if (ballY >= SCREEN_HEIGHT - BALL_SIZE)
  {
    ballY = SCREEN_HEIGHT - BALL_SIZE;
    ballYVelocity = -ballYVelocity;
  }

  // paddle collisions
  if ((ballX <= PADDLE_X_OFFSET + PADDLE_WIDTH) && (ballX + BALL_SIZE >= PADDLE_X_OFFSET))
  {
    if (ballY <= paddle1Y + PADDLE_HEIGHT && ballY + BALL_SIZE >= paddle1Y)
    {
      // rubberband ball outside of paddle
      ballX = PADDLE_X_OFFSET + PADDLE_WIDTH;
      processPaddleHit(paddle1Y, 1.0f);
    }
  }

  if ((ballX + BALL_SIZE >= SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH) && (ballX <= SCREEN_WIDTH - PADDLE_X_OFFSET))
  {
    if (ballY <= paddle2Y + PADDLE_HEIGHT && ballY + BALL_SIZE >= paddle2Y)
    {
      // rubberband ball outside of paddle
      ballX = SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH - BALL_SIZE;
      processPaddleHit(paddle2Y, -1.0f);
    }
  }

  // scoring
  if (ballX < 0)
  {
    pointWinner = 2; // right side (P2) wins point
  }
  else if (ballX > SCREEN_WIDTH)
  {
    pointWinner = 1;
  }
}