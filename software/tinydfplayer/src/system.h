// ===================================================================================
// Basic System Functions for ATtiny25/45/85                                  * v1.0 *
// ===================================================================================
//
// System clock functions available:
// ---------------------------------
// CLK_init()               init system clock prescaler according to F_CPU
// HSI_CAL_read()           read internal RC oscillator calibration value (OSCCAL)
// HSI_CAL_write(v)         write internal RC oscillator calibration value (OSCCAL)
//
// Watchdog Timer (WDT) functions available:
// -----------------------------------------
// WDT_start(ms)            start WDT reset with period in ms (16, 32, 64, ..., 8192)
// WDT_stop()               stop watchdog timer
// WDT_reset()              reset watchdog timer
// WDT_feed()               reset watchdog timer (alias)
//
// Delay (DLY) functions available:
// --------------------------------
// DLY_ticks(n)             delay n clock cycles
// DLY_cycles(n)            delay n clock cycles (alias)
// DLY_us(n)                delay n microseconds
// DLY_ms(n)                delay n milliseconds
//
// Sleep functions available:
// --------------------------
// SLEEP_set_IDLE()         set sleep mode to IDLE (timers and pin change interrupts run)
// SLEEP_set_ADC()          set sleep mode to ADC NOISE REDUCTION
// SLEEP_set_PDOWN()        set sleep mode to POWER-DOWN
// SLEEP_now()              start sleep mode (returns after wake-up interrupt)
//
// Reset (RST) functions available:
// --------------------------------
// RST_clearFlags()         clear all reset flags
// RST_wasWDT()             check if last reset was caused by watchdog
// RST_wasBrownout()        check if last reset was caused by brown-out
// RST_wasExternal()        check if last reset was caused by external reset pin
// RST_wasPower()           check if last reset was caused by power-on
//
// Interrupt (INT) functions available:
// ------------------------------------
// INT_enable()             global interrupt enable
// INT_disable()            global interrupt disable
// INT_SREG_read()          read status register (SREG)
// INT_SREG_write(v)        write status register (SREG)
// INT_ATOMIC_BLOCK { }     execute block without being interrupted
//
// EEPROM functions available:
// ---------------------------
// EEPROM_read(a)             read  8-bit byte from EEPROM address a
// EEPROM_read_byte(a)        read  8-bit byte from EEPROM address a (alias)
// EEPROM_read_word(a)        read 16-bit word from EEPROM address a
// EEPROM_read_block(p,a,l)   read block of length l from EEPROM address a to pointer p
// EEPROM_write(a,b)          write (update)  8-bit byte b to EEPROM address a
// EEPROM_write_byte(a,b)     write (update)  8-bit byte b to EEPROM address a (alias)
// EEPROM_write_word(a,w)     write (update) 16-bit word w to EEPROM address a
// EEPROM_write_block(p,a,l)  write block of length l to EEPROM address a from pointer p
//
// Notes:
// ------
// - The system clock is derived from the internal 8MHz RC oscillator (CKSEL = 0010) or,
//   for F_CPU = 16MHz, from the PLL (CKSEL = 0001). The fuses must match. CLK_init()
//   only sets the clock prescaler (CLKPR), so the CKDIV8 fuse does not matter.
// - The factory calibration of the RC oscillator is only accurate to about +/-10%.
//   A better value for OSCCAL can be found with a calibration tool and written with
//   HSI_CAL_write() before CLK_init().
// - F_CPU must be defined before system.h is included (e.g. in the makefile).
// - DLY_us() and DLY_ms() expect compile-time constants.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// ===================================================================================
// System Clock (CLK) Functions
// ===================================================================================
#ifndef F_CPU
  #define F_CPU               1000000   // default (8MHz / 8 with CKDIV8 fuse)
#endif

#include <avr/io.h>
#include <avr/wdt.h>
#include <avr/sleep.h>
#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <util/atomic.h>

// System clock prescaler (CLKPR)
#if   F_CPU == 16000000 || F_CPU == 8000000
  #define CLK_PRESC_VAL       0x00      // no prescaler
#elif F_CPU ==  4000000
  #define CLK_PRESC_VAL       0x01      // divide by 2
#elif F_CPU ==  2000000
  #define CLK_PRESC_VAL       0x02      // divide by 4
#elif F_CPU ==  1000000
  #define CLK_PRESC_VAL       0x03      // divide by 8
#elif F_CPU ==   500000
  #define CLK_PRESC_VAL       0x04      // divide by 16
#elif F_CPU ==   250000
  #define CLK_PRESC_VAL       0x05      // divide by 32
#else
  #warning Unsupported system clock frequency, prescaler is not set.
#endif

#ifdef CLK_PRESC_VAL
  #define CLK_init()          do {CLKPR = 1<<CLKPCE; CLKPR = CLK_PRESC_VAL;} while(0)
#else
  #define CLK_init()
#endif

#define HSI_CAL_read()        (OSCCAL)
#define HSI_CAL_write(v)      OSCCAL = (v)

// ===================================================================================
// Watchdog Timer (WDT) Functions
// ===================================================================================
#define WDT_start(ms)         wdt_enable( (ms) <=   16 ? WDTO_15MS  : (ms) <=   32 ? WDTO_30MS  : \
                                          (ms) <=   64 ? WDTO_60MS  : (ms) <=  128 ? WDTO_120MS : \
                                          (ms) <=  256 ? WDTO_250MS : (ms) <=  512 ? WDTO_500MS : \
                                          (ms) <= 1024 ? WDTO_1S    : (ms) <= 2048 ? WDTO_2S    : \
                                          (ms) <= 4096 ? WDTO_4S    : WDTO_8S )
#define WDT_stop()            do {MCUSR &= ~(1<<WDRF); wdt_disable();} while(0)
#define WDT_reset()           wdt_reset()
#define WDT_feed()            wdt_reset()

// ===================================================================================
// Delay (DLY) Functions
// ===================================================================================
#define DLY_ticks(n)          __builtin_avr_delay_cycles(n)
#define DLY_cycles(n)         __builtin_avr_delay_cycles(n)
#define DLY_us(n)             _delay_us(n)
#define DLY_ms(n)             _delay_ms(n)

// ===================================================================================
// Sleep Functions
// ===================================================================================
#define SLEEP_set_IDLE()      set_sleep_mode(SLEEP_MODE_IDLE)
#define SLEEP_set_ADC()       set_sleep_mode(SLEEP_MODE_ADC)
#define SLEEP_set_PDOWN()     set_sleep_mode(SLEEP_MODE_PWR_DOWN)
#define SLEEP_now()           sleep_mode()

// ===================================================================================
// Reset (RST) Functions
// ===================================================================================
#define RST_clearFlags()      MCUSR = 0
#define RST_wasWDT()          (MCUSR & (1<<WDRF))
#define RST_wasBrownout()     (MCUSR & (1<<BORF))
#define RST_wasExternal()     (MCUSR & (1<<EXTRF))
#define RST_wasPower()        (MCUSR & (1<<PORF))

// ===================================================================================
// Interrupt (INT) Functions
// ===================================================================================
#define INT_enable()          sei()
#define INT_disable()         cli()
#define INT_SREG_read()       (SREG)
#define INT_SREG_write(v)     SREG = (v)
#define INT_ATOMIC_BLOCK      ATOMIC_BLOCK(ATOMIC_RESTORESTATE)

// ===================================================================================
// EEPROM Functions
// ===================================================================================
#define EEPROM_read(a)            eeprom_read_byte((const uint8_t*)(a))
#define EEPROM_read_byte(a)       eeprom_read_byte((const uint8_t*)(a))
#define EEPROM_read_word(a)       eeprom_read_word((const uint16_t*)(a))
#define EEPROM_read_block(p,a,l)  eeprom_read_block((void*)(p), (const void*)(a), (l))
#define EEPROM_write(a,b)         eeprom_update_byte((uint8_t*)(a), (b))
#define EEPROM_write_byte(a,b)    eeprom_update_byte((uint8_t*)(a), (b))
#define EEPROM_write_word(a,w)    eeprom_update_word((uint16_t*)(a), (w))
#define EEPROM_write_block(p,a,l) eeprom_update_block((const void*)(p), (void*)(a), (l))

#ifdef __cplusplus
};
#endif
