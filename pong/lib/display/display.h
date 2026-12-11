#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "protocol.h"

constexpr int CHIP_SELECT = 10;
constexpr int RST = 9;
constexpr int COMMAND = 8; // what does this one do?

void initDisplay();
void drawModeSelect();
void drawSelectedMode(bool inWiFiMode);
void drawMenu();
void drawSelectedSpeed(int speedMode);
void drawText(char *text);
void drawServe(int paddle1Y, int paddle2Y);
void drawPlaying(int score1, int score2, int paddle1Y, int paddle2Y, int ballX, int ballY, bool full = false);
void drawScore(int score1, int score2);
void clearScreen();