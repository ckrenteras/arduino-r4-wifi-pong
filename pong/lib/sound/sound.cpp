#include <Arduino.h>
#include "sound.h"

#ifndef TESTING
#define GPT_OFF(r_gpt) ((r_gpt)->GTCR_b.CST = 0)
#define GPT_START(r_gpt) ((r_gpt)->GTCR_b.CST = 1)

struct Tone
{
    uint16_t freqHz;
    uint16_t durationMs;
};

// Table of Tone structs with frequency and duration for each sound type 
static const Tone TONES[SOUND_COUNT] = {
    {0, 0}, // SOUND_NONE
    {400, 40}, // SOUND_PADDLE: short, medium blip
    {660, 500}, // SOUND_WIN: higher, longer
    {220, 500}, // SOUND_LOSE: lower, longer
};

/*
 * Kicks off given GPT peripheral to count up to given number of ticks
 */
//                 R_GPT2 or R_GPT3
void startGPTcount(R_GPT0_Type *r_gpt, unsigned int ticks)
{
    GPT_OFF(r_gpt);
    // configure count
    r_gpt->GTCNT = 0;
    r_gpt->GTPR = ticks;
    GPT_START(r_gpt);
}

/*
 * starts the GPT count for a given tone
 */
static void startTone(int freq)
{
    startGPTcount(R_GPT2, CLOCKFREQ / (2 * freq));
}

/*
 * Configures given GPT peripheral with given divisor (determined by TPCS bits)
 * Does NOT start the GPT count yet
 */
//                R_GPT2 or R_GPT3    3-bit value
void configureGPT(R_GPT0_Type *r_gpt, unsigned int TPCS_bits)
{
    GPT_OFF(r_gpt);
    // Make sure nobody else can start the count
    r_gpt->GTSSR = (1 << R_GPT0_GTSSR_CSTRT_Pos); // only started w/ software
    r_gpt->GTPSR = (1 << R_GPT0_GTPSR_CSTOP_Pos); // only stopped w/ software

    // Divide the GPT clock
    r_gpt->GTCR = TPCS_bits << 24;
}

/*
 * Tells ICU to connect given MCU event (determined by IELS bits) to given CPU interrupt channel
 * and provided ISR
 */
//                         value 0-31               3-bit value             ISR function
void configureMCUInterrupt(unsigned int cpu_int_id, unsigned int IELS_bits, void (*isr)())
{
    R_ICU->IELSR[cpu_int_id] = IELS_bits << R_ICU_IELSR_IELS_Pos;
    NVIC_SetVector((IRQn_Type)cpu_int_id, (uint32_t)isr); // set vector entry to our handler
    NVIC_SetPriority((IRQn_Type)cpu_int_id, 14); // Priority lower than Serial (12)
    NVIC_EnableIRQ((IRQn_Type)cpu_int_id);
}

/* Interrupt functionality */
inline void clearIRQ(unsigned int cpu_int_id)
{
    R_ICU->IELSR_b[cpu_int_id].IR = 0;
    NVIC_ClearPendingIRQ((IRQn_Type)cpu_int_id);
}

/*
 * ISR for GPT3 (fires at period determined by GPT3)
 */
void soundEndISR()
{
    stopSound(); // GPT2 off, pin low
    GPT_OFF(R_GPT3);
    clearIRQ(TONE_INT);
}

/*
 * ISR for GPT2 (fires at frequency determined by GPT2)
 * toggles a GPIO pin low/high
 */
void pinISR()
{

    // toggle pin low/high
    R_PFS->PORT[OUT_PORT].PIN[OUT_PIN].PmnPFS_b.PODR ^= 1;
    // GPT_START(R_GPT2); // restart GPT2 count immediately
    clearIRQ(PIN_INT);
}


/*
 * Initializes GPT2 and GPT3 for sound output, and configures the speaker pin as an output
 */
void initSound()
{
    R_MSTP->MSTPCRD_b.MSTPD6 = 0;

    // pass correct TPCS bits to prescale GPT2
    configureGPT(R_GPT2, 0b010);
    // pass correct IELS bits to configure GPT2 ISR
    configureMCUInterrupt(PIN_INT, 0x06D, &pinISR);
    // setup GPT3 with bits for prescaling by 1024
    configureGPT(R_GPT3, 0b101);
    configureMCUInterrupt(TONE_INT, 0x075, &soundEndISR);

    // set speaker pin to output
    R_PFS->PORT[OUT_PORT].PIN[OUT_PIN].PmnPFS_b.PDR = 1;
}

/*
 * Takes in the SoundType from our enum and plays the corresponding frequency and duration associated with that sound by 
 * starting GPT2 and GPT3. If SOUND_NONE is passed in, or an invalid SoundType, does nothing. 
 */
void playSound(SoundType s)
{
    if (s == SOUND_NONE || s >= SOUND_COUNT)
        return;

    // stop any currently playing sound
    stopSound();

    const int GPT3_Hz = 46875;
    const Tone &t = TONES[s];

    if (t.freqHz != 0)
    {
        startTone(t.freqHz);
    }

    startGPTcount(R_GPT3, GPT3_Hz * t.durationMs / 1000);
}

/*
 * Stops any currently playing sound by turning off GPT2 and GPT3, clearing the interrupts, and setting the speaker pin low
 */
void stopSound()
{
    // turn GPT off
    GPT_OFF(R_GPT2);
    clearIRQ(PIN_INT);
    // turn pin off
    R_PFS->PORT[OUT_PORT]
        .PIN[OUT_PIN]
        .PmnPFS_b.PODR = 0;
}

#else
#include "../../test/call_log.h"
// Function stubs for testing cases
// Only playSound is called in FSM no other functions here need to trigger flags
void initSound() {}
void playSound(SoundType s) { logCall(C_PLAY_SOUND); }
void stopSound() {}
void soundEndISR() {}
void pinISR() {}
#endif
