#pragma once
#include <stdint.h>

enum Call : uint8_t {C_DRAW_MODE_SELECT, C_RESET_GAME, C_CLEAR_SCREEN, C_DRAW_TEXT,
    C_DRAW_MENU, C_DRAW_SELECTED_MODE, C_START_HOST_NETWORK, C_STOP_HOST_NETWORK,
    C_DRAW_SCORE, C_PREP_SERVE, C_DRAW_SELECTED_SPEED, C_DRAW_PLAYING, C_DRAW_SERVE,
    C_PLAY_SOUND};

constexpr int CALL_LOG_SIZE = 16;
extern Call callLog[CALL_LOG_SIZE];
extern int  callCount;
inline void logCall(Call c) { if (callCount < CALL_LOG_SIZE) callLog[callCount++] = c; }
inline void clearLog() { callCount = 0; }
bool called(Call c); // anywhere in the log
bool calledInOrder(const Call* seq, int n);  // exact sequence, if order matters

// knobs the tests set to control what the fake WiFi functions return
extern bool fakeStartHostResult;
extern bool fakeClientConnected;
extern bool fakeClientTimedOut;
