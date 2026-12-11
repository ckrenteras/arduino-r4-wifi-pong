#include <Arduino.h>
#include "tests.h"
#include "call_log.h"

HostInputs in{
    true,
    true, // doesnt matter
    true, // doesnt matter
    true, //doesnt matter
    0, //doesnt matter
    0 //doesnt matter
};

bool test_38() {
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    beforeReconnect = 5;
    drawFull = false;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_PLAYING};
    updateSM(in);
    return currentState == RECONNECTING 
            && hostNetworkStarted == true
            && calledInOrder(expected, 2)
            && beforeReconnect == 5
            && drawFull == true;
}


bool test_39() {
    clearLog();
    in.startJustPressed = true;
    in.gotClientPacket = true;
    hostNetworkStarted = true;
    beforeReconnect = 5;
    drawFull = false;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_PLAYING};
    updateSM(in);
    return currentState == PLAYING 
            && hostNetworkStarted == true
            && calledInOrder(expected, 2)
            && beforeReconnect == 5
            && drawFull == true;
}


bool test_40() {
    clearLog();
    currentState = SCORE;
    score1 = 7;
    score2 = 3;
    pointWinner = 0;
    hostWon = 1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT, C_PLAY_SOUND};
    updateSM(in);
    return currentState == GAME_OVER 
            && score1 == 3 
            && score2 == 7
            && hostWon == 0
            && calledInOrder(expected, 3);
}

bool test_41() {
    clearLog();
    currentState = SCORE;
    score1 = 3;
    score2 = 7;
    pointWinner = 0;
    hostWon = 0;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT, C_PLAY_SOUND};
    updateSM(in);
    return currentState == GAME_OVER 
            && score1 == 3 
            && score2 == 7
            && hostWon == 0
            && calledInOrder(expected, 3);
}



bool test_42() {
    clearLog();
    currentState = SCORE;
    in.clock = 15000;
    serveTimer = 0;
    score1 = 6;
    score2 = 6;
    pointWinner = 0;
    Call expected[] = {C_DRAW_SCORE, C_DRAW_SERVE, C_PREP_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && serveTimer == 15000  
            && score1 == 6 
            && score2 == 6
            && pointWinner == 0
            && calledInOrder(expected, 3);
}

bool test_43() {
    clearLog();
    currentState = GAME_OVER;
    in.startJustPressed = true;
    score1 = 7;
    score2 = 3;
    lastDrawnSpeedMode = 2;
    Call expected[] = { C_CLEAR_SCREEN, C_DRAW_MENU, C_RESET_GAME };
    updateSM(in);
    return currentState == MENU
         && calledInOrder(expected, 3)
         && (score1 == 0) 
         && (score2 == 0)
         && (lastDrawnSpeedMode == -1);
}

bool test_44() {
    clearLog();
    currentState = GAME_OVER;
    in.startJustPressed = false;
    score1 = 7;
    score2 = 3;
    updateSM(in);
    Call expected[] = { };
    return currentState == GAME_OVER && (score1 == 7)
            && (score2 == 3)
            && calledInOrder(expected, 0);
}

/*

struct HostInputs
{
  bool startJustPressed;
  bool clientPauseJustPressed;
  bool gotClientPacket;
  bool clientTimedOut;
  int p1Analog;
  unsigned long clock;
};
*/