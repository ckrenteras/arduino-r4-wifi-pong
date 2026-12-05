#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "physics.h"

constexpr int CHIP_SELECT = 10;
constexpr int RST = 9;
constexpr int COMMAND = 8; // what does this one do?

void initDisplay();
void resetMenuDrawStates();
void drawModeSelect();
void drawPlaying();
void drawMenu();
void clearScreen();