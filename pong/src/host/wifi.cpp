#include <Arduino.h>
#include <WiFiS3.h>
#include "wifi.h"
#include "watchdog.h"

#ifndef TESTING

static bool clientConnected = false;
static IPAddress clientIP;
static uint16_t clientPort = 0;
static uint16_t lastClientSeq = 0;
static unsigned long lastPacketMs = 0;

bool startAccessPoint(const char *ssid, const char *password)
{
    int status = WiFi.beginAP(ssid, password);
    return status == WL_AP_LISTENING;
}

bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port)
{
    bool accessPointReady = false;
    clientConnected = false;
    lastClientSeq = 0;
    lastPacketMs = 0;
    for (int i = 0; i < MAX_HOST_ATTEMPTS; i++)
    {
        petWDT(); // pet the watchdog to prevent reset while waiting for IP
        if (!accessPointReady)
        {
            accessPointReady = startAccessPoint(ssid, password);
        }
        if (accessPointReady && udp.begin(port))
        {
            Serial.print("AP started, host IP: ");
            Serial.println(WiFi.localIP());
            return true;
        }
        // arbitrary delay so we dont kill the radio
        delay(500);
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

void stopHostNetwork(WiFiUDP &udp)
{
    udp.stop(); // close socket, flush unread packets
    WiFi.end(); // turn off the network, reset radio
    clientConnected = false;
    lastClientSeq = 0;
    lastPacketMs = 0;
}

bool pollClientPacket(WiFiUDP &udp, ClientPacket &outPkt, bool acceptAnySeq)
{
    bool gotValid = false;
    uint8_t latchedPause = 0;
    ClientPacket temp;

    // drain the buffer and only act on the newest packet
    int packetSize = 0;
    while ((packetSize = udp.parsePacket()) > 0)
    {
        // if packet is malformed
        if (packetSize != static_cast<int>(sizeof(ClientPacket)))
        {
            // consume all of the garbage bytes from this malformed packet
            while (udp.read() >= 0)
            {
            }
            continue;
        }
        // use ClientPacket as a raw byte array (works bc there is no padding)
        int bytesRead = udp.read(reinterpret_cast<uint8_t *>(&temp), sizeof(ClientPacket));
        bool isNewer = !clientConnected || acceptAnySeq || (static_cast<int16_t>(temp.seq - lastClientSeq) > 0);
        if (isNewer)
        {
            // act on packet
            if (!clientConnected || acceptAnySeq)
            {
                clientIP = udp.remoteIP();
                clientPort = udp.remotePort();
            }

            if (temp.pauseBtn)
            {
                latchedPause = 1;
            }

            clientConnected = true;
            lastClientSeq = temp.seq;
            lastPacketMs = millis();
            outPkt = temp;
            outPkt.pauseBtn = latchedPause;
            gotValid = true;
            acceptAnySeq = false;
        }
    }

    return gotValid;
}

bool sendHostState(WiFiUDP &udp, const HostPacket &pkt)
{
    if (!clientConnected)
    {
        return false;
    }

    if (!udp.beginPacket(clientIP, clientPort))
    {
        return false;
    }

    udp.write(reinterpret_cast<const uint8_t *>(&pkt), sizeof(HostPacket));
    return udp.endPacket() == 1;
}

bool isClientConnected()
{
    return clientConnected;
}

bool isClientTimedOut()
{
    return clientConnected && (millis() - lastPacketMs >= NET_TIMEOUT_MS);
}

#else
#include "../../test/call_log.h"
bool startHostNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port)
{
    logCall(C_START_HOST_NETWORK);
    return fakeStartHostResult;
}
void stopHostNetwork(WiFiUDP &udp) { logCall(C_STOP_HOST_NETWORK); }
bool pollClientPacket(WiFiUDP &udp, ClientPacket &outPkt, bool acceptAnySeq) { return false; }
bool sendHostState(WiFiUDP &udp, const HostPacket &pkt) { return true; }
bool isClientConnected() { return fakeClientConnected; }
bool isClientTimedOut() { return fakeClientTimedOut; }
#endif
