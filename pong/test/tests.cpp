#include <Arduino.h>
#include "tests.h"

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



bool test_one() {
    currentState = GAME_OVER;
    HostInputs in{
        true,
        true, // doesnt matter
        true, // doesnt matter
        true, //doesnt matter
        2, //doesnt matter
        1000 //doesnt matter
    };

    score1 = 7;
    score2 = 3;
    updateSM(in);
    //"clearScreen() called
    //drawMenu() called
    //resetGame()" called
    return ((currentState == GAME_OVER) && (score1 == 7) && (score2 == 3));

}