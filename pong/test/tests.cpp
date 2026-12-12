#include <Arduino.h>
#include "tests.h"
#include "call_log.h"

HostInputs in{
    true,
    true,
    true,
    true,
    0, 
    0 
};

// See Host FSM spreadsheet for more detail info
// Test implemented per spreadsheet specifications

// test transition 0-0 in host FSM
bool test_0() {
    currentState = INIT;
    clearLog();
    score1 = 1;
    score2 = 1;
    beforePause = 1;
    beforeReconnect = 1;
    lastDrawnWiFiMode = 1;
    Call expected[] = {C_DRAW_MODE_SELECT, C_RESET_GAME, C_PREP_SERVE};
    updateSM(in);
    return currentState == MODE_SELECT
            && calledInOrder(expected, 3)
            && score1 == 0
            && score2 == 0
            && beforePause == -1
            && beforeReconnect == -1
            && lastDrawnWiFiMode == -1;
}

// test transition 1-2 in host FSM
bool test_1() {
    currentState = MODE_SELECT;
    clearLog();
    in.startJustPressed = true;
    in.p1Analog = 1000;
    inWiFiMode = false;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == WAIT_CONNECT
            && calledInOrder(expected, 2)
            && inWiFiMode == true;
}

// test transition 1-3 in host FSM
bool test_2() {
    currentState = MODE_SELECT;
    clearLog();
    in.startJustPressed = true;
    in.p1Analog = 3000;
    inWiFiMode = true;
    lastDrawnSpeedMode = 2;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_MENU};
    updateSM(in);
    return currentState == MENU
            && calledInOrder(expected, 2)
            && inWiFiMode == false
            && lastDrawnSpeedMode == -1;
}

// test transition 1-1a in host FSM
bool test_3() {
    currentState = MODE_SELECT;
    clearLog();
    in.startJustPressed = false;
    in.p1Analog = 1000;
    inWiFiMode = true;
    lastDrawnWiFiMode = false;
    lastDrawnWiFiMode = 0;
    Call expected[] = {C_DRAW_SELECTED_MODE};
    updateSM(in);
    return currentState == MODE_SELECT
            && calledInOrder(expected, 1)
            && inWiFiMode == true
            && lastDrawnWiFiMode == 1;
}

// test transition 1-1b in host FSM
bool test_4() {
    currentState = MODE_SELECT;
    clearLog();
    in.startJustPressed = false;
    in.p1Analog = 2050;
    inWiFiMode = true;
    lastDrawnWiFiMode = true;
    lastDrawnWiFiMode = 1;
    updateSM(in);
    return currentState == MODE_SELECT
            && callCount == 0
            && inWiFiMode == true
            && lastDrawnWiFiMode == 1;
}

// test transition 2-1a in host FSM
bool test_5() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = false;
    hostNetworkStarted = false;
    fakeStartHostResult = false;
    Call expected[] = {C_START_HOST_NETWORK, C_CLEAR_SCREEN, C_DRAW_MODE_SELECT};
    updateSM(in);
    fakeStartHostResult = true;
    return currentState == MODE_SELECT
            && calledInOrder(expected, 3)
            && hostNetworkStarted == false;

}

// test transition 2-3 in host FSM
bool test_6() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = true;
    hostNetworkStarted = true;
    lastDrawnSpeedMode = 1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_MENU};
    updateSM(in);
    return currentState == MENU
            && calledInOrder(expected, 2)
            && hostNetworkStarted == true
            && lastDrawnSpeedMode == -1;
}

// test transition 2-1b in host FSM
bool test_7() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = true;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_MODE_SELECT, C_STOP_HOST_NETWORK};
    updateSM(in);
    return currentState == MODE_SELECT 
            && calledInOrder(expected, 3)
            && hostNetworkStarted == false;
}

// test transition 2-2a in host FSM
bool test_8() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = false;
    hostNetworkStarted = false;
    fakeStartHostResult = true;
    lastClientPause = 1;
    hostSeq = 42;
    Call expected[] = {C_START_HOST_NETWORK};
    updateSM(in);
    return currentState == WAIT_CONNECT
            && calledInOrder(expected, 1)
            && hostNetworkStarted == true
            && lastClientPause == 0
            && hostSeq == 0;
}

// test transition 2-2b in host FSM
bool test_9() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    updateSM(in);
    return currentState == WAIT_CONNECT 
            && callCount == 0
            && hostNetworkStarted == true;
}

// test transition 2-3a in host FSM
bool test_10() {
    currentState = WAIT_CONNECT;
    clearLog();
    in.startJustPressed = true;
    in.gotClientPacket = true;
    hostNetworkStarted = true;
    lastDrawnSpeedMode = 1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_MENU,};
    updateSM(in);
    return currentState == MENU 
            && calledInOrder(expected, 2)
            && hostNetworkStarted == true
            && lastDrawnSpeedMode == -1;
}

// test transition 3-2 in host FSM
bool test_11() {
    currentState = MENU;
    clearLog();
    in.startJustPressed = true;
    in.clientTimedOut = true;
    in.p1Analog = 3000;
    inWiFiMode = true;
    speedMode = 2;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == WAIT_CONNECT 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && speedMode == 0;
}

// test transition 3-4 in host FSM
bool test_12() {
    currentState = MENU;
    clearLog();
    in.startJustPressed = true;
    in.clientTimedOut = false;
    in.clock = 5000;
    in.p1Analog = 1000;
    speedMode = 0;
    serveTimer = 0;
    pointWinner = 1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_SCORE, C_DRAW_SERVE, C_PREP_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && calledInOrder(expected, 4)
            && speedMode == 2
            && serveTimer == 5000
            && pointWinner == 0;
}

// test transition 3-3a in host FSM
bool test_13() {
    currentState = MENU;
    clearLog();
    in.startJustPressed = false;
    in.clientTimedOut = false;
    in.p1Analog = 2000;
    speedMode = 0;
    lastDrawnSpeedMode = -1;
    Call expected[] = {C_DRAW_SELECTED_SPEED};
    updateSM(in);
    return currentState == MENU 
            && calledInOrder(expected, 1)
            && speedMode == 1
            && lastDrawnSpeedMode == 1;
}

// test transition 3-3b in host FSM
bool test_14() {
    currentState = MENU;
    clearLog();
    in.startJustPressed = false;
    in.clientTimedOut = false;
    in.p1Analog = 3000;
    speedMode = 0;
    lastDrawnSpeedMode = 0;
    updateSM(in);
    return currentState == MENU 
            && callCount == 0
            && speedMode == 0
            && lastDrawnSpeedMode == 0;
}

// test transition 3-3c in host FSM
bool test_15() {
    currentState = MENU;
    clearLog();
    in.startJustPressed = false;
    in.clientTimedOut = true;
    in.p1Analog = 3000;
    speedMode = 0;
    lastDrawnSpeedMode = 0;
    inWiFiMode = false;
    updateSM(in);
    return currentState == MENU 
            && callCount == 0
            && speedMode == 0
            && lastDrawnSpeedMode == 0
            && inWiFiMode == false;
}

// test transition 4-9 in host FSM
bool test_16() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = true;
    in.clientTimedOut = true;
    inWiFiMode = true;
    beforeReconnect = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == RECONNECTING 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && beforeReconnect == 4;
}

// test transition 4-8a in host FSM
bool test_17() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = true;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    beforePause = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && beforePause == 4;
}

// test transition 4-8b in host FSM
bool test_18() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = true;
    in.clientTimedOut = false;
    inWiFiMode = true;
    beforePause = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && beforePause == 4;
}

// test transition 4-5 in host FSM
bool test_19() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    in.clock = 7000;
    serveTimer = 5000;
    drawFull = true;
    Call expected[] = {C_DRAW_PLAYING};
    updateSM(in);
    return currentState == PLAYING 
            && calledInOrder(expected, 1)
            && serveTimer == 0
            && drawFull == false;
}

// test transition 4-4a in host FSM
bool test_20() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    in.clock = 6999;
    serveTimer = 5000;
    Call expected[] = {C_DRAW_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && calledInOrder(expected, 1)
            && serveTimer == 5000;
}

// test transition 4-4b in host FSM
bool test_21() {
    currentState = SERVE;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = true;
    in.clock = 6000;
    serveTimer = 5000;
    inWiFiMode = false;
    Call expected[] = {C_DRAW_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && calledInOrder(expected, 1)
            && serveTimer == 5000
            && inWiFiMode == false;
}

// test transition 5-9 in host FSM
bool test_22() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = true;
    in.clientTimedOut = true;
    inWiFiMode = true;
    pointWinner = 0;
    beforeReconnect = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == RECONNECTING 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && pointWinner == 0
            && beforeReconnect == 5;
}

// test transition 5-8a in host FSM
bool test_23() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = true;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    inWiFiMode = true;
    pointWinner = 0;
    beforePause = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && pointWinner == 0
            && beforePause == 5;
}

// test transition 5-8b in host FSM
bool test_24() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = true;
    in.clientTimedOut = false;
    inWiFiMode = true;
    pointWinner = 0;
    beforePause = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && inWiFiMode == true
            && pointWinner == 0
            && beforePause == 5;
}

// test transition 5-6a in host FSM
bool test_25() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    score1 = 2;
    score2 = 4;
    pointWinner = 1;
    Call expected[] = {C_DRAW_SCORE};
    updateSM(in);
    return currentState == SCORE 
            && calledInOrder(expected, 1)
            && score1 == 3
            && score2 == 4
            && pointWinner == 0;
}

// test transition 5-6b in host FSM
bool test_26() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    score1 = 2;
    score2 = 4;
    pointWinner = 2;
    Call expected[] = {C_DRAW_SCORE};
    updateSM(in);
    return currentState == SCORE 
            && calledInOrder(expected, 1)
            && score1 == 2
            && score2 == 5
            && pointWinner == 0;
}

// test transition 5-5 in host FSM
bool test_27() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    score1 = 2;
    score2 = 4;
    pointWinner = 0;
    drawFull = true;
    Call expected[] = {C_DRAW_PLAYING};
    updateSM(in);
    return currentState == PLAYING 
            && calledInOrder(expected, 1)
            && score1 == 2
            && score2 == 4
            && pointWinner == 0
            && drawFull == false;
}

// test transition 5-8 in host FSM
bool test_28() {
    currentState = PLAYING;
    clearLog();
    in.startJustPressed = true;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    inWiFiMode = false;
    score1 = 2;
    pointWinner = 1;
    beforePause = -1;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && inWiFiMode == false
            && score1 == 2
            && pointWinner == 1
            && beforePause == 5;
}

// test transition 8-9 in host FSM
bool test_29() {
    currentState = PAUSED;
    clearLog();
    in.startJustPressed = true;
    in.clientTimedOut = true;
    inWiFiMode = true;
    beforePause = 5;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == RECONNECTING 
            && calledInOrder(expected, 2)
            && beforePause == 5
            && inWiFiMode == true
            && beforeReconnect == 8;
}

// test transition 8-5 in host FSM
bool test_30() {
    currentState = PAUSED;
    clearLog();
    in.startJustPressed = true;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    serveTimer = 5000;
    beforePause = 5;
    drawFull = false;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_PLAYING};
    updateSM(in);
    return currentState == PLAYING 
            && calledInOrder(expected, 2)
            && beforePause == 5
            && drawFull == true;
}

// test transition 8-4 in host FSM
bool test_31() {
    currentState = PAUSED;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = true;
    in.clientTimedOut = false;
    in.clock = 9000;
    inWiFiMode = true;
    serveTimer = 5000;
    beforePause = 4;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_SCORE, C_DRAW_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && calledInOrder(expected, 3)
            && beforePause == 4
            && inWiFiMode == true
            && serveTimer == 9000;
}

// test transition 8-8a in host FSM
bool test_32() {
    currentState = PAUSED;
    clearLog();
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    beforePause = 5;
    updateSM(in);
    return currentState == PAUSED 
            && callCount == 0
            && beforePause == 5;
}

// test transition 8-8b in host FSM
bool test_33() {
    currentState = PAUSED;
    clearLog();
    in.startJustPressed = true;
    in.clientPauseJustPressed = false;
    in.clientTimedOut = false;
    beforePause = -1;
    updateSM(in);
    return currentState == PAUSED 
            && callCount == 0
            && beforePause == -1;
}

// test transition 9-8 in host FSM
bool test_34() {
    currentState = RECONNECTING;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = true;
    beforeReconnect = 8;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT};
    updateSM(in);
    return currentState == PAUSED 
            && calledInOrder(expected, 2)
            && beforeReconnect == 8;
}


// test transition 9-5 in host FSM
bool test_35() {
    currentState = RECONNECTING;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = true;
    beforeReconnect = 5;
    drawFull = false;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_PLAYING};
    updateSM(in);
    return currentState == PLAYING 
            && drawFull == true
            && calledInOrder(expected, 2)
            && beforeReconnect == 5;
}

// test transition 9-1 in host FSM
bool test_36() {
    currentState = RECONNECTING;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = true;
    serveTimer = 5000;
    score1 = 3;
    score2 = 2;
    beforeReconnect = 4;
    in.clock = 12000;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_SCORE, C_DRAW_SERVE};
    updateSM(in);
    return currentState == SERVE 
            && serveTimer == 12000
            && calledInOrder(expected, 3)
            && score1 == 3
            && score2 == 2
            && beforeReconnect == 4;
}

// test transition 9-9 in host FSM
bool test_37() {
    currentState = RECONNECTING;
    clearLog();
    in.startJustPressed = true;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    score1 = 3;
    score2 = 2;
    beforeReconnect = 5;
    Call expected[] = {C_CLEAR_SCREEN, C_STOP_HOST_NETWORK, C_RESET_GAME, 
                        C_PREP_SERVE, C_DRAW_MODE_SELECT};
    updateSM(in);
    return currentState == MODE_SELECT 
            && hostNetworkStarted == false
            && calledInOrder(expected, 5)
            && score1 == 0
            && score2 == 0
            && beforeReconnect == 5;
}

// test transition 9-9 in host FSM
bool test_38() {
    currentState = RECONNECTING;
    clearLog();
    in.startJustPressed = false;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    beforeReconnect = 5;
    drawFull = true;
    updateSM(in);
    return currentState == RECONNECTING 
            && hostNetworkStarted == true
            && callCount == 0
            && beforeReconnect == 5
            && drawFull == true;
}

// test transition 9-5 in host FSM
bool test_39() {
    clearLog();
    currentState = RECONNECTING;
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

// test transition 6-a in host FSM
bool test_40() {
    clearLog();
    currentState = SCORE;
    score1 = 7;
    score2 = 3;
    pointWinner = 0;
    hostWon = 0;
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT, C_PLAY_SOUND};
    updateSM(in);
    return currentState == GAME_OVER 
            && score1 == 7
            && score2 == 3
            && hostWon == 1
            && calledInOrder(expected, 3);
}

// test transition 6-7b in host FSM
bool test_41() {
    clearLog();
    currentState = SCORE;
    score1 = 3;
    score2 = 7;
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


// test transition 6-4 in host FSM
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

// test transition 7-3 in host FSM
bool test_43() {
    clearLog();
    currentState = GAME_OVER;
    in.startJustPressed = true;
    score1 = 7;
    score2 = 3;
    lastDrawnSpeedMode = 2;
    Call expected[] = { C_CLEAR_SCREEN, C_DRAW_MENU, C_RESET_GAME, C_PREP_SERVE};
    updateSM(in);
    return currentState == MENU
         && calledInOrder(expected, 4)
         && (score1 == 0) 
         && (score2 == 0)
         && (lastDrawnSpeedMode == -1);
}

// test transition 7-7 in host FSM
bool test_44() {
    clearLog();
    currentState = GAME_OVER;
    in.startJustPressed = false;
    score1 = 7;
    score2 = 3;
    updateSM(in);
    return currentState == GAME_OVER && (score1 == 7)
            && (score2 == 3)
            && callCount == 0;
}

bool test_sequence_1()
{
    clearLog();
    currentState = SERVE;
    in.clientTimedOut = false;
    in.clientPauseJustPressed = false;
    in.startJustPressed = false;
    in.clock = 3000;
    serveTimer = 500;
    drawFull = true;
    updateSM(in);
    if (currentState != PLAYING || serveTimer != 0 || drawFull)
    {
        return false;
    }

    // player 2 moves paddle, hits ball, then:
    in.startJustPressed = true;
    beforePause = -1;
    updateSM(in);
    if (currentState != PAUSED || beforePause != PLAYING)
    {
        return false;
    }

    in.startJustPressed = true;
    drawFull = false;
    updateSM(in);
    if (currentState != PLAYING || !drawFull)
    {
        return false;
    }

    // player 1 moves paddle, misses ball, then:
    pointWinner = 2;
    in.clientTimedOut = false;
    in.startJustPressed = false;
    in.clientPauseJustPressed = false;
    score2 = 6;
    updateSM(in);
    if (currentState != SCORE || pointWinner != 0 || score2 != 7)
    {
        return false;
    }

    score1 = 1;  // pick reachable state
    hostWon = 1; // this will change
    updateSM(in);

    if (currentState != GAME_OVER || hostWon != 0)
    {
        return false;
    }

    Call expected[] = {
        C_DRAW_PLAYING,
        C_CLEAR_SCREEN,
        C_DRAW_TEXT,
        C_CLEAR_SCREEN,
        C_DRAW_PLAYING,
        C_DRAW_SCORE,
        C_CLEAR_SCREEN,
        C_DRAW_TEXT,
        C_PLAY_SOUND};

    return calledInOrder(expected, 9);
}

bool test_sequence_2()
{
    clearLog();
    currentState = MODE_SELECT;
    in.startJustPressed = true;
    inWiFiMode = true;
    in.p1Analog = 1500;
    updateSM(in);
    if (currentState != WAIT_CONNECT)
    {
        Serial.println(currentState);
        return false;
    }
    lastClientPause = 1;
    hostSeq = 42;
    hostNetworkStarted = false;
    fakeStartHostResult = true;
    in.gotClientPacket = false;
    in.startJustPressed = false;
    updateSM(in);
    if (currentState != WAIT_CONNECT || !hostNetworkStarted || hostSeq != 0 || lastClientPause != 0)
    {
        return false;
    }

    // client presses button, they change state and connect to the host, then:
    hostNetworkStarted = true;
    in.gotClientPacket = true;
    lastDrawnSpeedMode = 1;
    updateSM(in);
    if (currentState != MENU || lastDrawnState != -1)
    {
        return false;
    }

    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT, C_START_HOST_NETWORK, C_CLEAR_SCREEN, C_DRAW_MENU};
    return calledInOrder(expected, 5);
}

bool test_sequence_3()
{
    clearLog();
    currentState = PLAYING;
    inWiFiMode = true;
    in.clientTimedOut = true;
    beforeReconnect = -1;
    updateSM(in);
    if (currentState != RECONNECTING || beforeReconnect != PLAYING)
    {
        return false;
    }

    // client recognizes host timeout, changes its state, continues to be timed out, then:
    in.startJustPressed = true;
    in.gotClientPacket = false;
    hostNetworkStarted = true;
    updateSM(in);
    if (currentState != MODE_SELECT || hostNetworkStarted)
    {
        return false;
    }
    Call expected[] = {C_CLEAR_SCREEN, C_DRAW_TEXT, C_CLEAR_SCREEN, C_STOP_HOST_NETWORK, C_RESET_GAME, C_PREP_SERVE, C_DRAW_MODE_SELECT};
    return calledInOrder(expected, 7);
}

