// ===================================================================================
// Software UART Functions (interrupt-driven, full-duplex) for ATtiny25/45/85 * v1.0 *
// ===================================================================================
//
// Timing (F_CPU = 8MHz, 9600 baud): Timer0 counts with 1MHz, one bit takes 104 timer
// ticks (104.17us, error -0.16%). The compare registers are simply advanced by 104
// ticks for each bit, the 8-bit overflow of the timer does no harm.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "uart_soft.h"

// ===================================================================================
// UART Parameter Checks and Definitions
// ===================================================================================
#define UART_TICKS    ((F_CPU / 8 + UART_BAUD / 2) / UART_BAUD)  // timer ticks per bit

#if UART_TICKS > 255
  #error UART_BAUD too low for F_CPU
#elif UART_TICKS < 48
  #error UART_BAUD too high for F_CPU
#endif

#if PIN_TXD != PB1
  #error PIN_TXD must be PB1 (OC0B)
#endif

#if PIN_RXD > PB5 || PIN_RXD == PIN_TXD
  #error Invalid PIN_RXD
#endif

#if UART_RXBUF & (UART_RXBUF - 1)
  #error UART_RXBUF must be a power of 2
#endif

#define UART_SETNEXT_HIGH()   TCCR0A |=  (1<<COM0B0)  // set OC0B on next compare match
#define UART_SETNEXT_LOW()    TCCR0A &= ~(1<<COM0B0)  // clear OC0B on next compare match

// ===================================================================================
// UART Variables
// ===================================================================================
static volatile uint8_t  UART_rxbuf[UART_RXBUF];  // RX ring buffer
static volatile uint8_t  UART_rxhead;             // buffer write index
static volatile uint8_t  UART_rxtail;             // buffer read index
static volatile uint8_t  UART_rxdata;             // byte currently received
static volatile uint8_t  UART_rxbits;             // remaining RX bits (incl. stop bit)
static volatile uint16_t UART_txframe;            // remaining TX bits (LSB first)
static volatile uint8_t  UART_txbits;             // number of remaining TX bits

// ===================================================================================
// UART Functions
// ===================================================================================

// Init UART
void UART_init(void) {
  TCCR0A = (1<<COM0B1) | (1<<COM0B0);             // OC0B: set on compare match
  TCCR0B = (1<<FOC0B)                             // force OC0B HIGH (idle state)
         | (1<<CS01);                             // start timer, prescaler 8
  PIN_output(PIN_TXD);                            // TX pin as output (driven by OC0B)
  PIN_pullup(PIN_RXD);                            // pullup on RX pin (idle HIGH)
  INT_ATOMIC_BLOCK {
    PCINT_FLAG_clear();                           // clear pin change interrupt flag
    PIN_INT_enable(PIN_RXD);                      // enable pin change interrupt on RX
    PCINT_enable();                               // enable pin change interrupts
  }
  INT_enable();                                   // global interrupt enable
}

// Check if UART is ready to write
uint8_t UART_ready(void) {
  return !(TIMSK & (1<<OCIE0B));                  // ready if TX interrupt is off
}

// Check if there is something to read
uint8_t UART_available(void) {
  return UART_rxhead != UART_rxtail;              // something in the buffer?
}

// Read character via UART
uint8_t UART_read(void) {
  while(!UART_available());                       // wait for character
  uint8_t data = UART_rxbuf[UART_rxtail];         // read character from buffer
  UART_rxtail = (UART_rxtail + 1) & (UART_RXBUF - 1); // move tail
  return data;                                    // return character
}

// Send character via UART
void UART_write(uint8_t data) {
  while(!UART_ready());                           // wait for previous character
  UART_txframe = data | 0x0300;                   // data bits, stop bit, idle bit
  UART_txbits  = 10;                              // number of bits after start bit
  INT_ATOMIC_BLOCK {                              // must be done in time:
    UART_SETNEXT_LOW();                           // start bit on next compare match
    OCR0B  = TCNT0 + 16;                          // start bit in 16us
    TIFR   = (1<<OCF0B);                          // clear compare match flag
    TIMSK |= (1<<OCIE0B);                         // enable compare match interrupt
  }
}

// Send buffer via UART
void UART_writeBuffer(const uint8_t* buf, uint8_t len) {
  while(len--) UART_write(*buf++);                // write buffer
}

// ===================================================================================
// Interrupt Service Routines
// ===================================================================================

// TX: called right after OC0B has changed to the current bit, prepares the next bit
ISR(TIM0_COMPB_vect) {
  OCR0B += UART_TICKS;                            // time of next bit
  if(UART_txbits) {                               // more bits to send?
    if(UART_txframe & 1) UART_SETNEXT_HIGH();     // next bit is 1
    else                 UART_SETNEXT_LOW();      // next bit is 0
    UART_txframe >>= 1;                           // shift frame
    UART_txbits--;                                // decrease bit counter
  }
  else TIMSK &= ~(1<<OCIE0B);                     // all done: stop TX interrupt
}

// RX: falling edge of start bit detected
ISR(PCINT0_vect) {
  if(PIN_read(PIN_RXD)) return;                   // only falling edges are of interest
  OCR0A = TCNT0 + UART_TICKS + (UART_TICKS / 2) - UART_RXLAT; // middle of first data bit
  TIFR  = (1<<OCF0A);                             // clear compare match flag
  TIMSK |= (1<<OCIE0A);                           // enable compare match interrupt
  PIN_INT_disable(PIN_RXD);                       // no pin change interrupts while receiving
  UART_rxbits = 9;                                // 8 data bits + stop bit
}

// RX: sample next bit in its middle
ISR(TIM0_COMPA_vect) {
  uint8_t bit = PIN_read(PIN_RXD);                // sample RX pin first
  OCR0A += UART_TICKS;                            // time of next bit
  if(--UART_rxbits) {                             // data bit?
    UART_rxdata >>= 1;                            // shift in from the left (LSB first)
    if(bit) UART_rxdata |= 0x80;
  }
  else {                                          // stop bit
    TIMSK &= ~(1<<OCIE0A);                        // stop RX sampling
    if(bit) {                                     // valid stop bit?
      uint8_t next = (UART_rxhead + 1) & (UART_RXBUF - 1);
      if(next != UART_rxtail) {                   // buffer not full?
        UART_rxbuf[UART_rxhead] = UART_rxdata;    // store byte
        UART_rxhead = next;                       // move head
      }
    }
    PCINT_FLAG_clear();                           // clear pin change flag
    PIN_INT_enable(PIN_RXD);                      // wait for next start bit
  }
}
