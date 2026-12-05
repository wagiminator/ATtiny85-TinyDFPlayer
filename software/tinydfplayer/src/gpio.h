// ===================================================================================
// Basic GPIO Functions for ATtiny25/45/85                                    * v1.0 *
// ===================================================================================
//
// Pins must be defined as PB0, PB1, .., PB5 - e.g.:
// #define PIN_LED PB3      // LED on pin PB3
//
// PIN functions available:
// ------------------------
// PIN_input(PIN)           set PIN as INPUT (*)
// PIN_output(PIN)          set PIN as OUTPUT
// PIN_pullup(PIN)          enable internal PULLUP resistor on PIN (input only)
// PIN_pulloff(PIN)         disable internal PULLUP resistor on PIN (*)
//
// PIN_low(PIN)             set PIN output value to LOW (*)
// PIN_high(PIN)            set PIN output value to HIGH
// PIN_toggle(PIN)          toggle PIN output value
// PIN_read(PIN)            read PIN input value
// PIN_write(PIN, val)      write PIN output value (0 = LOW / 1 = HIGH)
//
// PIN_enable(PIN)          enable digital input buffer of PIN (*)
// PIN_disable(PIN)         disable digital input buffer of PIN (for analog inputs)
//
// PIN_INT_enable(PIN)      enable pin change interrupt on PIN
// PIN_INT_disable(PIN)     disable pin change interrupt on PIN (*)
// PCINT_enable()           enable pin change interrupts (vector: PCINT0_vect)
// PCINT_disable()          disable pin change interrupts (*)
// PCINT_FLAG_read()        read pin change interrupt flag
// PCINT_FLAG_clear()       clear pin change interrupt flag
//
// PORT functions available:
// -------------------------
// PORTB_input()            set complete PORT as input
// PORTB_output()           set complete PORT as output
// PORTB_low()              set complete PORT output value to LOW
// PORTB_high()             set complete PORT output value to HIGH
// PORTB_write(val)         write PORT output value
// PORTB_toggle()           toggle PORT output value
// PORTB_read()             read PORT input value
//
// ADC functions available:
// ------------------------
// ADC_init()               init and enable ADC, 10-bit, single-shot, VCC as reference
// ADC_enable()             enable analog-to-digital converter (ADC)
// ADC_disable()            disable ADC
//
// ADC_input(PIN)           select PIN as ADC input (PB2, PB3, PB4, PB5)
// ADC_input_VBG()          set internal 1.1V bandgap reference as ADC input
// ADC_input_TEMP()         set internal temperature sensor as ADC input (needs 1.1V ref)
// ADC_input_GND()          set ground as ADC input
//
// ADC_REF_VCC()            select VCC as ADC reference (*)
// ADC_REF_1V1()            select internal 1.1V as ADC reference
// ADC_REF_2V56()           select internal 2.56V as ADC reference
//
// ADC_read()               sample and read 10-bit ADC value
// ADC_read_VDD()           sample and read VDD in mV (with nominal 1.1V bandgap voltage)
// ADC_start()              start ADC conversion
// ADC_isRunning()          check if ADC is sampling
//
// Notes:
// ------
// - (*) reset state
// - The pin designators PB0..PB5 are defined by avr/io.h as bit numbers 0..5.
// - ADC input pins: PB5 (ADC0), PB2 (ADC1), PB4 (ADC2), PB3 (ADC3). PB5 is also the
//   RESET pin. It can be used as an analog input as long as the voltage stays above
//   the reset threshold (about 40% of VCC).
// - The bandgap voltage of the ATtiny85 varies between 1.0V and 1.2V. ADC_read_VDD()
//   uses the nominal value; for an accurate result the bandgap voltage has to be
//   measured and used instead.
// - ADC_read_VDD() changes reference and input settings.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// PIN Functions
// ===================================================================================
#define PIN_input(x)        DDRB  &= ~(1<<(x))
#define PIN_output(x)       DDRB  |=  (1<<(x))
#define PIN_pullup(x)       PORTB |=  (1<<(x))
#define PIN_pulloff(x)      PORTB &= ~(1<<(x))

#define PIN_low(x)          PORTB &= ~(1<<(x))
#define PIN_high(x)         PORTB |=  (1<<(x))
#define PIN_toggle(x)       PINB   =  (1<<(x))
#define PIN_read(x)         (PINB &   (1<<(x)))
#define PIN_write(x, v)     ((v) ? (PIN_high(x)) : (PIN_low(x)))

#define PIN_enable(x)       DIDR0 &= ~(1<<(x))
#define PIN_disable(x)      DIDR0 |=  (1<<(x))

#define PIN_INT_enable(x)   PCMSK |=  (1<<(x))
#define PIN_INT_disable(x)  PCMSK &= ~(1<<(x))
#define PCINT_enable()      GIMSK |=  (1<<PCIE)
#define PCINT_disable()     GIMSK &= ~(1<<PCIE)
#define PCINT_FLAG_read()   (GIFR &   (1<<PCIF))
#define PCINT_FLAG_clear()  GIFR   =  (1<<PCIF)

// ===================================================================================
// PORT Functions
// ===================================================================================
#define PORTB_input()       DDRB  = 0x00
#define PORTB_output()      DDRB  = 0x3f
#define PORTB_low()         PORTB = 0x00
#define PORTB_high()        PORTB = 0x3f
#define PORTB_write(v)      PORTB = (v)
#define PORTB_toggle()      PINB  = 0x3f
#define PORTB_read()        (PINB)

// ===================================================================================
// ADC Functions
// ===================================================================================

// Define ADC prescaler according to F_CPU for 50kHz <= CLK_ADC <= 200kHz
#if   F_CPU > 12800000
  #define ADC_PRESC         7                     // divide by 128
#elif F_CPU >  6400000
  #define ADC_PRESC         6                     // divide by 64
#elif F_CPU >  3200000
  #define ADC_PRESC         5                     // divide by 32
#elif F_CPU >  1600000
  #define ADC_PRESC         4                     // divide by 16
#elif F_CPU >   800000
  #define ADC_PRESC         3                     // divide by 8
#else
  #define ADC_PRESC         2                     // divide by 4
#endif

#define ADC_enable()        ADCSRA |=  (1<<ADEN)
#define ADC_disable()       ADCSRA &= ~(1<<ADEN)
#define ADC_start()         ADCSRA |=  (1<<ADSC)
#define ADC_isRunning()     (ADCSRA &  (1<<ADSC))

#define ADC_REF_VCC()       ADMUX &= ~((1<<REFS2) | (1<<REFS1) | (1<<REFS0))
#define ADC_REF_1V1()       ADMUX  =  (ADMUX & ~((1<<REFS2) | (1<<REFS0))) | (1<<REFS1)
#define ADC_REF_2V56()      ADMUX  =  (ADMUX & ~(1<<REFS0)) | (1<<REFS2) | (1<<REFS1)

// Set GPIO pin as ADC input
#define ADC_input(PIN)      ADMUX  =  (ADMUX & 0xf0) | \
                            ((PIN) == PB5 ? 0 : (PIN) == PB2 ? 1 : (PIN) == PB4 ? 2 : 3)

#define ADC_input_VBG()     ADMUX  =  (ADMUX & 0xf0) | 0x0c
#define ADC_input_GND()     ADMUX  =  (ADMUX & 0xf0) | 0x0d
#define ADC_input_TEMP()    ADMUX  =  (ADMUX & 0xf0) | 0x0f

// ADC init
static inline void ADC_init(void) {
  ADMUX  = 0;                                 // VCC as reference, right adjusted
  ADCSRA = (1<<ADEN)                          // enable ADC, single shot
         | ADC_PRESC;                         // set prescaler
}

// ADC read (10-bit, single shot)
static inline uint16_t ADC_read(void) {
  ADCSRA |= (1<<ADSC);                        // start sampling
  while(ADCSRA & (1<<ADSC));                  // wait until sampling complete
  return ADC;                                 // return sample value
}

// Sample and read supply voltage (VDD) in millivolts (mV)
static inline uint16_t ADC_read_VDD(void) {
  ADC_REF_VCC();                              // select VCC as ADC reference
  ADC_input_VBG();                            // set bandgap reference as ADC input
  DLY_ms(1);                                  // give time to settle
  ADC_read();                                 // first sample is discarded
  uint16_t raw = ADC_read();                  // sample bandgap reference
  if(!raw) return 0xffff;                     // prevent division by zero
  return((1100UL * 1024) / raw);              // calculate and return VDD in mV
}

#ifdef __cplusplus
};
#endif
