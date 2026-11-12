#pragma once

#include <Arduino.h>
#include <FspTimer.h>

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

extern volatile GameState currentState;

constexpr int P1_POT_PIN = A1;
constexpr int P2_POT_PIN = A2;

constexpr int PADDLE_WIDTH = 5;
constexpr int PADDLE_HEIGHT = 20;
constexpr int SCREEN_WIDTH = 160;
constexpr int SCREEN_HEIGHT = 128;
constexpr int BALL_SIZE = 4;
constexpr int PADDLE_X_OFFSET = 10;

extern int speedMode; // 0 = slow, 1 = medium, 2 = fast

extern volatile int p1Analog, p2Analog;
extern volatile bool inWiFiMode;

extern int score1, score2;
extern volatile int pointWinner;
extern volatile float ballX, ballY;     // top-left of the square ball
extern volatile int paddle1Y, paddle2Y; // top-left of the paddles

void prepServe();
void resetGame();
void updatePhysics(timer_callback_args_t *arg);
void checkCollisions();