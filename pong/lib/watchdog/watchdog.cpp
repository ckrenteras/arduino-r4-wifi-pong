#include <Arduino.h>
#include "watchdog.h"

/*
 * Configures the WDT to reset the CPU when it expires, and enables the WDT to continue running while debugging 
 */
void initWDT()
{
    // configure the WDT to reset the CPU
    R_WDT->WDTCR = 0b11 << 12 | 0b11 << 8 | 0b1000 << 4 | 0b11;

    // configure the WDT to reset the CPU when it expires
    R_WDT->WDTRCR = 0b1 << 7;

    // Enable WDT when debugger is connected so that the timer continues to run while debugging
    // not necessary in final product
    R_DEBUG->DBGSTOPCR_b.DBGSTOP_WDT = 0;
    R_WDT->WDTSR = 0; // clear watchdog status;
}

/*
 * Pets the watchdog timer by writing 0x00 and then 0xFF to the WDTRR register. This resets the watchdog timer and prevents it from expiring and resetting the CPU
 * when the code is operating normally. This function gets called periodically in the main loop to ensure that the watchdog timer does not expire and reset the CPU. 
 */
void petWDT()
{
    R_WDT->WDTRR = 0x00;
    R_WDT->WDTRR = 0xFF;
}
