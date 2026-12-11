#include <Arduino.h>
#include "wifi.h"
#include "../src/host/physics.h"

extern volatile GameState currentState = INIT;
extern volatile bool inWiFiMode = false;
extern bool hostNetworkStarted = false;
extern int lastDrawnSpeedMode = -1;
extern unsigned long serveTimer;
extern volatile int pointWinner = 0;
extern int beforePause = -1;
extern int beforeReconnect = -1;
extern int lastDrawnWiFiMode = -1;
extern int lastDrawnSpeedMode = -1;