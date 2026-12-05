#include "display.h"

static Adafruit_ST7735 screen = Adafruit_ST7735(CHIP_SELECT, COMMAND, RST);
static int lastDrawnState = -1;
static int lastDrawnWiFiMode = -1;  // -1 = never, 0 = local, 1 = wifi
static int lastDrawnSpeedMode = -1; // -1 = never, 0 = slow, 1 = medium, 2 = fast

void initDisplay()
{
    screen.initR(INITR_GREENTAB); // is this right?
    screen.invertDisplay(false);
    screen.setRotation(1); // landscape mode
    screen.setSPISpeed(8000000);
    screen.fillScreen(ST77XX_BLACK);
}

void resetMenuDrawStates()
{
    lastDrawnWiFiMode = -1;
}

void drawModeSelect()
{
    if (lastDrawnState != MODE_SELECT)
    {
        screen.fillScreen(ST77XX_BLACK);
        screen.setTextSize(2);
        screen.setTextColor(ST77XX_WHITE);
        screen.setCursor(56, 15);
        screen.print("PONG");

        screen.setTextSize(1);
        screen.setCursor(47, 110);
        screen.print("Press START");

        lastDrawnState = MODE_SELECT;
        lastDrawnWiFiMode = -1; // force draw the block below
    }

    if (lastDrawnWiFiMode != (int)inWiFiMode)
    {
        screen.setTextSize(1);
        screen.setTextColor(!inWiFiMode ? ST77XX_BLACK : ST77XX_WHITE,
                            !inWiFiMode ? ST77XX_WHITE : ST77XX_BLACK);
        screen.setCursor(44, 55);
        screen.print("LOCAL (2P)");

        screen.setTextColor(inWiFiMode ? ST77XX_BLACK : ST77XX_WHITE,
                            inWiFiMode ? ST77XX_WHITE : ST77XX_BLACK);
        screen.setCursor(44, 75);
        screen.print("WIFI  (1P)");

        lastDrawnWiFiMode = (int)inWiFiMode;
    }
}

void drawPlaying()
{
    // remove later
    screen.fillScreen(ST77XX_BLACK);
    // score
    screen.setTextSize(1);
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(SCREEN_WIDTH / 2 - 10, 2);
    screen.print(score1);
    screen.print("  ");
    screen.print(score2);

    // midline
    screen.drawFastVLine(SCREEN_WIDTH / 2, 0, SCREEN_HEIGHT, ST77XX_WHITE);

    // paddles
    screen.drawRect(PADDLE_X_OFFSET, paddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    screen.fillRect(PADDLE_X_OFFSET, paddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    screen.drawRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);

    // ball
    screen.drawRect(ballX, ballY, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
    screen.fillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
}

void drawMenu()
{
    // refactor copied code later
    if (lastDrawnState != MENU)
    {
        screen.fillScreen(ST77XX_BLACK);
        screen.setTextSize(2);
        screen.setTextColor(ST77XX_WHITE);
        screen.setCursor(56, 15);
        screen.print("PONG");

        screen.setTextSize(1);
        screen.setCursor(47, 110);
        screen.print("Press START");

        lastDrawnState = MENU;
        lastDrawnSpeedMode = -1; // force block below
    }

    if (lastDrawnSpeedMode != speedMode)
    {
        screen.setTextSize(1);
        screen.setTextColor((speedMode == 0) ? ST77XX_BLACK : ST77XX_WHITE,
                            (speedMode == 0) ? ST77XX_WHITE : ST77XX_BLACK);
        screen.setCursor(SCREEN_WIDTH / 2 - 10, 50);
        screen.print("slow");

        screen.setTextColor((speedMode == 1) ? ST77XX_BLACK : ST77XX_WHITE,
                            (speedMode == 1) ? ST77XX_WHITE : ST77XX_BLACK);
        screen.setCursor(SCREEN_WIDTH / 2 - 10, 70);
        screen.print("medium");

        screen.setTextColor((speedMode == 2) ? ST77XX_BLACK : ST77XX_WHITE,
                            (speedMode == 2) ? ST77XX_WHITE : ST77XX_BLACK);
        screen.setCursor(SCREEN_WIDTH / 2 - 10, 90);
        screen.print("fast");

        lastDrawnSpeedMode = (int)speedMode;
    }
}