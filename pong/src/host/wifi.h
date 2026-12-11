#pragma once
#include <Arduino.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include "protocol.h"

static constexpr int MAX_HOST_ATTEMPTS = 5;

bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port);
void stopHostNetwork(WiFiUDP &udp);
bool pollClientPacket(WiFiUDP &udp, ClientPacket &outPkt, bool acceptAnySeq = false);
bool sendHostState(WiFiUDP &udp, const HostPacket &pkt);
bool isClientConnected();
bool isClientTimedOut();