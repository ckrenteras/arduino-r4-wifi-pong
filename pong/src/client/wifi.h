#pragma once
#include <Arduino.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include "protocol.h"

static constexpr int MAX_CLIENT_ATTEMPTS = 5;

bool startClientNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port);
void stopClientNetwork(WiFiUDP &udp);
bool pollHostPacket(WiFiUDP &udp, HostPacket &outPkt, bool acceptAnySeq = false);
bool sendClientData(WiFiUDP &udp, const ClientPacket &pkt);
bool isHostConnected();
bool isHostTimedOut();