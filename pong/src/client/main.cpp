#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include "display.h"
#include "secrets.h"
#include "wifi.h"
#include "watchdog.h"
#include "sound.h"

constexpr int START_BTN = 2;
constexpr int POT_PIN = A1;

HostPacket hostPkt{};

unsigned long lastDrawnFrame;
constexpr int FRAME_DELAY = 33; // 33 millis per frame -> ~30 FPS
bool lastStartState = HIGH;
static int lastGameState = -1;

WiFiUDP udp;
const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;
int num_host_attempts;

bool clientNetworkStarted = false;
uint16_t clientSeq = 0;
bool startJustPressed = 0;

enum ClientState : uint8_t
{
    C_INIT = 0,
    C_MENU = 1,
    C_CONNECTING = 2,
    C_LISTENING = 3,
};

volatile ClientState currentState = C_INIT;
volatile int paddleY = 0;

static void broadcastIfConnected()
{
    if (!clientNetworkStarted)
    {
        return;
    }

    ClientPacket pkt{};
    pkt.seq = ++clientSeq;
    pkt.paddleY = static_cast<uint8_t>(paddleY);
    pkt.pauseBtn = startJustPressed;
    sendClientData(udp, pkt); // think this can be identical to sendHostState
}

void setup()
{
    Serial.begin(115200);
    initSound();
    initWDT();
    petWDT();
    initDisplay();
    pinMode(START_BTN, INPUT_PULLUP); // active-low!
    // pinMode(PAUSE_BTN, INPUT_PULLUP);
    analogWriteResolution(12);
    analogReadResolution(12);
}

void loop()
{
    if (millis() - lastDrawnFrame >= FRAME_DELAY)
    {
        paddleY = analogRead(POT_PIN);
        paddleY = map(paddleY, 0, 4095, SCREEN_HEIGHT - PADDLE_HEIGHT, 0);

        lastDrawnFrame = millis();
        bool gotHostPacket = false;

        bool currentStartState = digitalRead(START_BTN);
        // bool currentPauseState = digitalRead(PAUSE_BTN);
        startJustPressed = (lastStartState == HIGH && currentStartState == LOW);

        lastStartState = currentStartState;

        // unsigned long tPollStart = millis();
        if (clientNetworkStarted)
        {
            bool acceptAnySeq = (currentState == C_CONNECTING); // ?
            gotHostPacket = pollHostPacket(udp, hostPkt, acceptAnySeq);
            if (gotHostPacket && hostPkt.soundEvent == SOUND_PADDLE)
            {
                // receipt of win/lose sound events are discarded here; checked in C_LISTENING instead
                playSound(SOUND_PADDLE);
            }
        }

        // unsigned long tPollEnd = millis();
        // unsigned long tDrawStart = millis();
        switch (currentState)
        {

        case C_INIT: // S0
            // t0-1
            initDisplay();
            drawText("Press button to start");
            currentState = C_MENU;
            break;
        case C_MENU:              // S1
            if (startJustPressed) // t1-2
            {
                clearScreen();
                drawText("Connecting...");
                currentState = C_CONNECTING;
                break;
            }
            break;
        case C_CONNECTING: // S2
            // state logic
            if (!clientNetworkStarted)
            {
                clientNetworkStarted = startClientNetwork(ssid, password, udp, UDP_PORT);
                if (clientNetworkStarted)
                {
                    clientSeq = 0;
                }
            }

            if (!clientNetworkStarted)
            { // t2-1
                clearScreen();
                drawText("Press button to start");
                currentState = C_MENU;
                break;
            }
            else if (gotHostPacket)
            { // t2-3
                Serial.println("Connected");
                clearScreen();
                drawServe(hostPkt.paddle1Y, hostPkt.paddle2Y);
                currentState = C_LISTENING;
                break;
            }
            break;
        case C_LISTENING: // S3
            if (isHostTimedOut())
            { // 3-2
                clearScreen();
                drawText("Connecting");
                currentState = C_CONNECTING;
                break;
            }
            else
            { // 2-2
                if (lastGameState != hostPkt.state && !(lastGameState == SERVE && hostPkt.state == PLAYING) && !(lastGameState == SCORE && hostPkt.state == SERVE) && !(lastGameState == PLAYING && hostPkt.state == SCORE))
                {
                    clearScreen();
                }
                switch (hostPkt.state)
                {
                case MENU:
                    drawText("Waiting for host...");
                    break;
                case SERVE:
                    drawScore(hostPkt.score1, hostPkt.score2);
                    drawServe(hostPkt.paddle1Y, hostPkt.paddle2Y);
                    break;
                case PLAYING:
                    drawPlaying(hostPkt.score1, hostPkt.score2, hostPkt.paddle1Y, hostPkt.paddle2Y, hostPkt.ballX, hostPkt.ballY, hostPkt.drawFull); // maybe draw paddle locally
                    break;
                case SCORE:
                    drawScore(hostPkt.score1, hostPkt.score2);
                    break;
                case PAUSED:
                    drawText("Paused");
                    break;
                case GAME_OVER:
                    if (lastGameState != GAME_OVER)
                    {
                        playSound(hostPkt.hostWon ? SOUND_LOSE : SOUND_WIN);
                    }
                    if (hostPkt.hostWon)
                    {
                        drawText("You lost :(");
                    }
                    else
                    {
                        drawText("You won!");
                    }
                    break;
                default:
                    break;
                }
                lastGameState = hostPkt.state;
            }
        }
        // unsigned long tDrawEnd = millis();
        // unsigned long tSendStart = millis();
        broadcastIfConnected();
        // unsigned long tSendEnd = millis();

        // unsigned long frameMs = tSendEnd - frameStart;
        // totalPollMs += (tPollEnd - tPollStart);
        // totalDrawMs += (tDrawEnd - tDrawStart);
        // totalSendMs += (tSendEnd - tSendStart);
        // if (frameMs > maxFrameMs)
        // {
        //     maxFrameMs = frameMs;
        // }
        // ++frameCount;

        // // Report once per second
        // if (fpsWindowStart == 0)
        // {
        //     fpsWindowStart = frameStart;
        // }
        // unsigned long windowElapsed = tSendEnd - fpsWindowStart;
        // if (windowElapsed >= 1000)
        // {
        //     float fps = (frameCount * 1000.0f) / windowElapsed;
        //     Serial.print("FPS: ");
        //     Serial.print(fps, 1);
        //     Serial.print(" | avg(ms) poll=");
        //     Serial.print(totalPollMs / frameCount);
        //     Serial.print(" draw=");
        //     Serial.print(totalDrawMs / frameCount);
        //     Serial.print(" send=");
        //     Serial.print(totalSendMs / frameCount);
        //     Serial.print(" | maxFrame=");
        //     Serial.print(maxFrameMs);
        //     Serial.println(" ms");

        //     fpsWindowStart = tSendEnd;
        //     frameCount = 0;
        //     totalPollMs = 0;
        //     totalDrawMs = 0;
        //     totalSendMs = 0;
        //     maxFrameMs = 0;
        // }
    }
    petWDT();
}