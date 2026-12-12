#include "display.h"

#ifndef TESTING
static Adafruit_ST7735 screen = Adafruit_ST7735(CHIP_SELECT, COMMAND, RST);

static int lastDrawnPaddle1Y;
static int lastDrawnPaddle2Y;
static int lastDrawnBallX;
static int lastDrawnBallY;

// Loads starting, blank screen, immediately transitions to game_mode in FSM
void initDisplay()
{
    screen.initR(INITR_GREENTAB); 
    screen.invertDisplay(false);
    screen.setRotation(1); // landscape mode
    screen.setSPISpeed(8000000);
    screen.fillScreen(ST77XX_BLACK);
}

// Draw host side opening screen, prompting button press to start game
void drawModeSelect()
{
    screen.fillScreen(ST77XX_BLACK);
    screen.setTextSize(2);
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(56, 15);
    screen.print("PONG");

    screen.setTextSize(1);
    screen.setCursor(47, 110);
    screen.print("Press START");
}

// Highlight the gamemode the user is hovering over based on potentiometer adc value
void drawSelectedMode(bool inWiFiMode)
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
}

// Display for MENU state 
void drawMenu()
{
    
    screen.setTextSize(2);
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(56, 15);
    screen.print("PONG");

    screen.setTextSize(1);
    screen.setCursor(47, 110);
    screen.print("Press START");
}

// On blank screen draw selectable speed modes that change color based on cursor placement
void drawSelectedSpeed(int speedMode)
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
}

// Helper function to draw some specified text (e.g. paused, reconnecting, etc.)
void drawText(char *text)
{
    screen.setTextSize(1);
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(SCREEN_WIDTH / 2 - strlen(text) / 2 * 5, SCREEN_HEIGHT / 2 - 4);
    screen.print(text);
}

// Ball is drawn in the center of the screen at the start of each new point
// Generate this display
// Paddle at whatever heiht set by potentiometer
void drawServe(int paddle1Y, int paddle2Y)
{
    // draw midline
    screen.drawFastVLine(SCREEN_WIDTH / 2, 0, SCREEN_HEIGHT, ST77XX_WHITE);

    // put ball in the middle
    screen.fillRect(lastDrawnBallX, lastDrawnBallY, BALL_SIZE, BALL_SIZE, ST77XX_BLACK);
    screen.fillRect(SCREEN_WIDTH / 2 - BALL_SIZE / 2, SCREEN_HEIGHT / 2 - BALL_SIZE / 2, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
    lastDrawnBallX = SCREEN_WIDTH / 2 - BALL_SIZE / 2;
    lastDrawnBallY = SCREEN_HEIGHT / 2 - BALL_SIZE / 2;

    // draw whole paddles
    screen.fillRect(PADDLE_X_OFFSET, 0, PADDLE_WIDTH, SCREEN_HEIGHT, ST77XX_BLACK);
    screen.fillRect(PADDLE_X_OFFSET, paddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, 0, PADDLE_WIDTH, SCREEN_HEIGHT, ST77XX_BLACK);
    screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);

    lastDrawnPaddle1Y = paddle1Y;
    lastDrawnPaddle2Y = paddle2Y;
}

// Takes in current player scores, paddle heights, ball position, and whether or not to redraw full screen
// Show mid-gameplay display
// drawFull if coming from reconnecting or paused, otherwise just redraw frame-to-frame differences
void drawPlaying(int score1, int score2, int paddle1Y, int paddle2Y, int ballX, int ballY, bool full)
{
    // erase ball and score
    screen.fillRect(lastDrawnBallX, lastDrawnBallY, BALL_SIZE, BALL_SIZE, ST77XX_BLACK);

    // draw delta between paddle positions
    if (full)
    {
        screen.fillRect(PADDLE_X_OFFSET, 0, PADDLE_WIDTH, SCREEN_HEIGHT, ST77XX_BLACK);
        screen.fillRect(PADDLE_X_OFFSET, paddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
        screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, 0, PADDLE_WIDTH, SCREEN_HEIGHT, ST77XX_BLACK);
        screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    }
    else
    {
        if (paddle1Y < lastDrawnPaddle1Y)
        {
            screen.fillRect(PADDLE_X_OFFSET, paddle1Y, PADDLE_WIDTH, lastDrawnPaddle1Y - paddle1Y, ST77XX_WHITE);
            screen.fillRect(PADDLE_X_OFFSET, paddle1Y + PADDLE_HEIGHT, PADDLE_WIDTH, lastDrawnPaddle1Y - paddle1Y, ST77XX_BLACK);
        }
        else if (paddle1Y > lastDrawnPaddle1Y)
        {
            screen.fillRect(PADDLE_X_OFFSET, lastDrawnPaddle1Y + PADDLE_HEIGHT, PADDLE_WIDTH, paddle1Y - lastDrawnPaddle1Y, ST77XX_WHITE);
            screen.fillRect(PADDLE_X_OFFSET, lastDrawnPaddle1Y, PADDLE_WIDTH, paddle1Y - lastDrawnPaddle1Y, ST77XX_BLACK);
        }

        if (paddle2Y < lastDrawnPaddle2Y)
        {
            screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, lastDrawnPaddle2Y - paddle2Y, ST77XX_WHITE);
            screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, paddle2Y + PADDLE_HEIGHT, PADDLE_WIDTH, lastDrawnPaddle2Y - paddle2Y, ST77XX_BLACK);
        }
        else if (paddle2Y > lastDrawnPaddle2Y)
        {
            screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, lastDrawnPaddle2Y + PADDLE_HEIGHT, PADDLE_WIDTH, paddle2Y - lastDrawnPaddle2Y, ST77XX_WHITE);
            screen.fillRect(SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH, lastDrawnPaddle2Y, PADDLE_WIDTH, paddle2Y - lastDrawnPaddle2Y, ST77XX_BLACK);
        }
    }

    drawScore(score1, score2);

    // draw midline
    if (full)
    {
        screen.drawFastVLine(SCREEN_WIDTH / 2, 0, SCREEN_HEIGHT, ST77XX_WHITE);
    }
    else
    {
        screen.drawFastVLine(SCREEN_WIDTH / 2, lastDrawnBallY, BALL_SIZE, ST77XX_WHITE);
        screen.drawFastVLine(SCREEN_WIDTH / 2, 2, 8, ST77XX_WHITE);
    }

    // draw ball
    screen.fillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);

    // store paddle positions, ball position
    lastDrawnPaddle1Y = paddle1Y;
    lastDrawnPaddle2Y = paddle2Y;
    lastDrawnBallX = ballX;
    lastDrawnBallY = ballY;
}

// Draw running score on the top of the screen
void drawScore(int score1, int score2)
{
    screen.fillRect(SCREEN_WIDTH / 2 - 12, 2, 36, 8, ST77XX_BLACK);
    screen.setTextSize(1);
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(SCREEN_WIDTH / 2 - 12, 2);
    screen.print(String(score1) + "  " + String(score2));
}

// Draw a blank screen
void clearScreen()
{
    screen.fillScreen(ST77XX_BLACK);
}

#else
// stubs for testing, only set off flags that they were called to confirm
// FSM output correctness
#include "../../test/call_log.h"
void initDisplay() {}
void drawModeSelect() { logCall(C_DRAW_MODE_SELECT); }
void drawSelectedMode(bool inWiFiMode) { logCall(C_DRAW_SELECTED_MODE); }
void drawMenu() { logCall(C_DRAW_MENU); }
void drawSelectedSpeed(int speedMode) { logCall(C_DRAW_SELECTED_SPEED); }
void drawText(char *text) { logCall(C_DRAW_TEXT); }
void drawServe(int paddle1Y, int paddle2Y) { logCall(C_DRAW_SERVE); }
void drawPlaying(int score1, int score2, int paddle1Y, int paddle2Y, int ballX, int ballY, bool full) { logCall(C_DRAW_PLAYING); }
void drawScore(int score1, int score2) { logCall(C_DRAW_SCORE); }
void clearScreen() { logCall(C_CLEAR_SCREEN); }
#endif
