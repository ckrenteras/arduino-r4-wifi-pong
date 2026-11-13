#include "display.h"

static Adafruit_ST7735 screen = Adafruit_ST7735(CHIP_SELECT, COMMAND, RST);
static int lastDrawnState = -1;
static int lastDrawnWiFiMode = -1; // -1 = never, 0 = local, 1 = wifi

void initDisplay()
{
    screen.initR(INITR_GREENTAB); // is this right?
    screen.setRotation(1);        // landscape mode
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