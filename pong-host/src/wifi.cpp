#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "wifi.h"
#include "secrets.h"
#include <WiFiS3.h>

bool startAccessPoint(const char *ssid, const char *password)
{
    int status = WiFi.beginAP(ssid, password);
    return status == WL_AP_LISTENING;
}

bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port)
{
    bool accessPointReady = false;
    for (int i = 0; i < MAX_HOST_ATTEMPTS; i++)
    {
        if (!accessPointReady)
        {
            accessPointReady = startAccessPoint(ssid, password);
        }
        if (accessPointReady && udp.begin(port))
        {
            return true;
        }
    }

    if (!accessPointReady)
    {
        Serial.println("Could not start access point");
    }
    else
    {
        Serial.println("Could not open UDP port");
    }
    return false;
}

bool receiveClientData(WiFiUDP &udp, char (&dataIn)[16])
{
    const int packetSize = udp.parsePacket();
    if (packetSize <= 0)
    {
        Serial.println("Client sent 0 byte packet :(");
        return false;
    }

    if (packetSize != 16)
    { /// dk if this is right not sure what packet size actually is
        while (udp.read() >= 0)
        {
        }
        Serial.println("Packet size not as expected");
        return false;
    }
    return udp.read(dataIn, sizeof(dataIn));
}