// ===================================================================================
// Software UART Functions (interrupt-driven, full-duplex) for ATtiny25/45/85 * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// UART_init()              Init UART with 8N1 and BAUD rate defined below
// UART_ready()             Check if UART is ready to write
// UART_available()         Check if there is something to read
// UART_read()              Read character via UART (waits until available)
// UART_write(c)            Send character via UART (waits until ready)
// UART_writeBuffer(buf,len) Send buffer (*buf) with length (len) via UART
//
// Notes:
// ------
// - Timer0 runs freely with prescaler 8 and serves as the time base for both
//   directions. Timer0 can't be used for anything else.
// - TX uses compare match B. The hardware sets or clears pin OC0B (PB1) exactly at
//   the start of each bit, the interrupt only prepares the next bit. This makes the
//   bit timing independent of interrupt latency. PIN_TXD must therefore be PB1.
// - RX uses a pin change interrupt to detect the falling edge of the start bit and
//   compare match A to sample each bit in its middle. Received bytes are stored in
//   a ring buffer. PIN_RXD can be any pin of port B. No other pin change interrupts
//   may be used.
// - Sending and receiving can take place at the same time (full-duplex).
// - The accuracy of the internal oscillator determines the reliability of the
//   connection. Up to about 3% deviation are tolerated.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "gpio.h"

// UART parameters (can be overwritten in config.h)
#include "../config.h"
#ifndef PIN_TXD
#define PIN_TXD               PB1         // TX pin (must be PB1 / OC0B)
#endif
#ifndef PIN_RXD
#define PIN_RXD               PB4         // RX pin (any pin of port B)
#endif
#ifndef UART_BAUD
#define UART_BAUD             9600        // UART baud rate
#endif
#define UART_RXBUF            32          // RX ring buffer size (power of 2)
#define UART_RXLAT            4           // RX interrupt latency in timer ticks (us @ 8MHz)

// UART functions
void UART_init(void);                     // init UART
uint8_t UART_ready(void);                 // check if UART is ready to write
uint8_t UART_available(void);             // check if there is something to read
uint8_t UART_read(void);                  // read character via UART
void UART_write(uint8_t data);            // send character via UART
void UART_writeBuffer(const uint8_t* buf, uint8_t len); // send buffer via UART

#ifdef __cplusplus
};
#endif
