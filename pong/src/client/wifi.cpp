#include <Arduino.h>
#include <WiFiS3.h>
#include "wifi.h"
#include "watchdog.h"

static bool hostConnected = false;
static IPAddress hostIP;
static uint16_t hostPort = 0;
static uint16_t lastHostSeq = 0;
static unsigned long lastPacketMs = 0;

/*
 * Given an SSID and password, attempts to join the associated, existing access point.
 * Returns true if the connection is successful, false otherwise. 
 */
static bool joinAccessPoint(const char *ssid, const char *password)
{
    int status = WiFi.begin(ssid, password);
    return status == WL_CONNECTED;
}

/*
 * Given an SSID and password, attempts to join the associated, existing access point and open a UDP port for communication.
 * Returns true if the connection is successful and the UDP port is opened, false otherwise.
 */
bool startClientNetwork(const char *ssid, const char *password, WiFiUDP &udp, uint16_t port)
{
    bool accessPointJoined = false;
    hostConnected = false;
    lastHostSeq = 0;
    lastPacketMs = 0;

    if (WiFi.status() == WL_NO_MODULE)
    {
        Serial.println("No WiFi module detected");
        return false;
    }
    for (int i = 0; i < MAX_CLIENT_ATTEMPTS; i++)
    {
        petWDT(); // pet the watchdog to prevent reset while waiting for IP
        if (!accessPointJoined)
        {
            accessPointJoined = joinAccessPoint(ssid, password);
        }
        if (accessPointJoined)
        {
            delay(1000); // wait for host to assign an IP address
            if (udp.begin(port))
            {
                Serial.print("Connected to host, client IP: ");
                Serial.println(WiFi.localIP());
                return true;
            }
        }
        // arbitrary delay so we dont kill the radio -- matches host delay
        delay(500);
    }
    if (!accessPointJoined)
    {
        Serial.println("Could not connect to access point");
    }
    else
    {
        Serial.println("Could not open UDP port");
    }
    return false;
}

/*
 * Stops the client network by closing the UDP port and turning off the WiFi module. Resets the host connection state. 
 */
void stopClientNetwork(WiFiUDP &udp)
{
    udp.stop(); // close socket and flush unread packets
    WiFi.end(); // turn off the network and reset radio
    hostConnected = false;
    lastHostSeq = 0;
    lastPacketMs = 0;
}

/*
 * Polls the UDP port for incoming host packets and returns true if a valid packet is received, false otherwise. 
 * Stores the valid packet in outPkt and updates the host connection state. 
 */
bool pollHostPacket(WiFiUDP &udp, HostPacket &outPkt, bool acceptAnySeq)
{
    HostPacket temp;
    bool gotValid = false;

    // drain the buffer and only act on the newest packet
    int packetSize = 0;
    while ((packetSize = udp.parsePacket()) > 0)
    {
        // if packet is malformed
        if (packetSize != static_cast<int>(sizeof(HostPacket)))
        {
            // consume all of the garbage bytes from this malformed packet
            while (udp.read() >= 0)
            {
            }
            continue;
        }
        // use HostPacket as a raw byte array (now with no padding)
        int bytesRead = udp.read(reinterpret_cast<uint8_t *>(&temp), sizeof(HostPacket));
        bool isNewer = !hostConnected || acceptAnySeq || (static_cast<int16_t>(temp.seq - lastHostSeq) > 0);
        if (isNewer)
        {
            if (!hostConnected || acceptAnySeq)
            {
                hostIP = udp.remoteIP();
                hostPort = udp.remotePort();
            }
            hostConnected = true;
            lastHostSeq = temp.seq;
            lastPacketMs = millis();
            outPkt = temp;
            gotValid = true;
            acceptAnySeq = false;
        }
    }
    return gotValid;
}

/*
 * Sends a ClientPacket to the host over the established UDP connection. 
 * Returns true if the packet is successfully sent, false otehrwise. 
 */
bool sendClientData(WiFiUDP &udp, const ClientPacket &pkt)
{
    if (!udp.beginPacket(HOST_IP_STR, UDP_PORT))
    {
        return false;
    }

    udp.write(reinterpret_cast<const uint8_t *>(&pkt), sizeof(ClientPacket));
    return udp.endPacket() == 1;
}

// returns true if the client is connected to the host and false otherwise
bool isHostConnected()
{
    return hostConnected;
}

// returns true if the client has not received a packet from the host within the timeout period and false otherwise. 
bool isHostTimedOut()
{
    return hostConnected && (millis() - lastPacketMs >= NET_TIMEOUT_MS);
}