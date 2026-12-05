#pragma once
#include <Arduino.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>

static constexpr int MAX_HOST_ATTEMPTS = 5;
static constexpr unsigned long CLIENT_TIMEOUT_MS = 2000;

// compiler extension that ensures there is zero padding between fields
struct __attribute__((packed)) ClientPacket
{
    uint16_t seq;    // not necessary but cheap QOL improvement
    uint8_t paddleY; // from 0 to (screen height - paddle height)
    uint8_t pauseBtn;
};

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
    uint8_t soundEvent; // will use later, 0 = no sound
};

bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port);
void stopHostNetwork(WiFiUDP &udp);
// returns true if a newer valid was received
bool pollClientPacket(WiFiUDP &udp, ClientPacket &outPkt, bool acceptAnySeq = false);
bool sendHostState(WiFiUDP &udp, const HostPacket &pkt);
bool isClientConnected();
bool isClientTimedOut();
