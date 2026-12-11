#pragma once

#include <Arduino.h>
#include <FspTimer.h>
#include "protocol.h"
#include "sound.h"
extern volatile GameState currentState;

constexpr int P1_POT_PIN = A1;
constexpr int P2_POT_PIN = A2;

extern int speedMode; // 0 = slow, 1 = medium, 2 = fast

extern volatile int p1Analog, p2Analog;
extern volatile bool inWiFiMode;
extern volatile int paddleHitCount;

extern int score1, score2;
extern volatile int pointWinner;
extern volatile float ballX, ballY;     // top-left of the square ball
extern volatile int paddle1Y, paddle2Y; // top-left of the paddles

void prepServe();
void resetGame();
void updatePhysics(timer_callback_args_t *arg);