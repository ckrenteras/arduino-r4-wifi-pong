#pragma once
#include <Arduino.h>
#include "protocol.h"

struct HostInputs {
  bool startJustPressed;
  bool clientPauseJustPressed;
  bool gotClientPacket;
  bool clientTimedOut;
  int p1Analog;
  unsigned long clock;
};

void updateSM(HostInputs in);


extern bool hostNetworkStarted;
extern unsigned long serveTimer;
extern unsigned long lastDrawnFrame;
extern int lastDrawnWiFiMode;
extern int lastDrawnSpeedMode;
extern int beforePause;
extern int beforeReconnect;
extern int win;
extern uint8_t lastClientPause;
extern uint16_t hostSeq;
extern bool hostWon;
extern int lastDrawnState;
extern bool drawFull;
