#include <Arduino.h>
#include "watchdog.h"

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

void petWDT()
{
    R_WDT->WDTRR = 0x00;
    R_WDT->WDTRR = 0xFF;
}
