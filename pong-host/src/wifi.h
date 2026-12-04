#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFiUdp.h>

static constexpr int MAX_HOST_ATTEMPTS = 5;

bool startAccessPoint(const char *ssid, const char *password);
bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port);
bool receiveClientData(WiFiUDP &udp, char (&dataIn)[16]);