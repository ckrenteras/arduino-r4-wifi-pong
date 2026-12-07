#pragma once
#include <Arduino.h>


const unsigned int PIN_INT = 31;
const unsigned int TONE_INT = 29;

const int CLOCKFREQ = (48 * 1000 * 1000)/ 16;
// constants below correspond to pin D4
const int OUT_PORT = 1;
const int OUT_PIN = 6;

enum SoundType : uint8_t {
    SOUND_NONE = 0,
    SOUND_PADDLE,
    SOUND_WIN,
    SOUND_LOSE,
    SOUND_COUNT
};

void initSound();
void playSound(SoundType s);
void stopSound();
void soundEndISR();
void pinISR();