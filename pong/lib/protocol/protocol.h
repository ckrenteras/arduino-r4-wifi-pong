#pragma once
#include <stdint.h>

static constexpr uint16_t UDP_PORT = 2390;
static constexpr const char *HOST_IP_STR = "192.168.4.1";
static constexpr unsigned long NET_TIMEOUT_MS = 2000;
static constexpr char WIFI_SSID[] = "pong_host";

static constexpr int SCREEN_WIDTH = 160;
static constexpr int SCREEN_HEIGHT = 128;
static constexpr int PADDLE_WIDTH = 5;
static constexpr int PADDLE_HEIGHT = 20;
static constexpr int PADDLE_X_OFFSET = 10;
static constexpr int BALL_SIZE = 4;

enum GameState : uint8_t
{
    INIT = 0,
    MODE_SELECT = 1,
    WAIT_CONNECT = 2,
    MENU = 3,
    SERVE = 4,
    PLAYING = 5,
    SCORE = 6,
    GAME_OVER = 7,
    PAUSED = 8,
    RECONNECTING = 9
};

struct __attribute__((packed)) ClientPacket
{
    uint16_t seq;
    uint8_t paddleY;  // 0 to (SCREEN_HEIGHT - PADDLE_HEIGHT)
    uint8_t pauseBtn; // 0 = released, 1 = pressed
};

// TODO: compress
struct __attribute__((packed)) HostPacket
{
    uint16_t seq;
    uint8_t state;
    uint8_t speedMode;
    uint8_t score1;
    uint8_t score2;
    uint8_t paddle1Y;
    uint8_t paddle2Y;
    int16_t ballX;
    int16_t ballY;
    uint8_t soundEvent; // 0 = no sound
    uint8_t hostWon;
    uint8_t drawFull;
};

static_assert(sizeof(ClientPacket) == 4, "ClientPacket must be 4 bytes");
static_assert(sizeof(HostPacket) == 15, "HostPacket must be 15 bytes");