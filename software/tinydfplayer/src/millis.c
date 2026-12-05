// ===================================================================================
// Millis Functions for ATtiny25/45/85                                        * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "millis.h"

#define MIL_TOP   ((F_CPU / 64 / 1000) - 1)       // timer TOP value for 1ms period

#if (F_CPU % 64000) || (MIL_TOP > 255)
  #error Unsupported F_CPU for millis (must be divisible by 64000, max 16MHz)
#endif

static volatile uint32_t MIL_counter = 0;         // millis counter

// Init millis counter (Timer1)
void MIL_init(void) {
  OCR1C  = MIL_TOP;                               // set TOP value (period)
  OCR1A  = MIL_TOP;                               // interrupt once per period
  TCCR1  = (1<<CTC1)                              // clear timer on compare match
         | (1<<CS12) | (1<<CS11) | (1<<CS10);     // prescaler 64
  INT_ATOMIC_BLOCK {
    TIMSK |= (1<<OCIE1A);                         // enable compare match interrupt
  }
  INT_enable();                                   // global interrupt enable
}

// Timer1 interrupt service routine (every millisecond)
ISR(TIMER1_COMPA_vect) {
  MIL_counter++;                                  // increase millis counter
}

// Read millis counter value
uint32_t MIL_read(void) {
  uint32_t result;
  INT_ATOMIC_BLOCK {                              // atomic read
    result = MIL_counter;                         // get millis counter value
  }
  return result;                                  // return value
}
