// ===================================================================================
// Millis Functions for ATtiny25/45/85                                        * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// MIL_init()               init and start millis counter
// MIL_read()               read current millis counter value (32-bit)
//
// Notes:
// ------
// - Timer1 runs in CTC mode with a period of exactly one millisecond and increases the
//   counter in the compare match A interrupt. Timer0 stays free for other tasks.
// - F_CPU must be divisible by 64000 (e.g. 16MHz, 8MHz, 4MHz, 2MHz, 1MHz).
// - The counter keeps running in IDLE sleep mode, but not in POWER-DOWN.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// Millis functions
void MIL_init(void);              // init and start millis counter
uint32_t MIL_read(void);          // read millis counter value

#ifdef __cplusplus
};
#endif
