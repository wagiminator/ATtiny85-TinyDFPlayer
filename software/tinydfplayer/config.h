// ===================================================================================
// Project:   TinyDFPlayer - MP3-Player based on ATtiny85 and DFPlayer Mini
// Version:   v2.1
// Year:      2026
// Author:    Stefan Wagner
// Github:    https://github.com/wagiminator
// EasyEDA:   https://easyeda.com/wagiminator
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// ===================================================================================
//
// Description:
// ------------
// User configuration of the TinyDFPlayer firmware (pins, timing, calibration).

#pragma once

// ===================================================================================
// Pin Assignments (see schematic, all pins are on port B)
// ===================================================================================
#define PIN_SDA         PB0     // OLED SDA (I2C data, external 4k7 pullup)
#define PIN_TXD         PB1     // to RX of DFPlayer via 1k resistor (must be PB1 / OC0B)
#define PIN_SCL         PB2     // OLED SCL (I2C clock, external 4k7 pullup)
#define PIN_POTI        PB3     // wiper of volume potentiometer (ADC3)
#define PIN_RXD         PB4     // from TX of DFPlayer
#define PIN_KEYS        PB5     // button voltage divider on RESET pin (ADC0)

// ===================================================================================
// Clock and Communication
// ===================================================================================
#define OSC_CAL         0       // OSCCAL value from calibration, 0: use factory value
#define UART_BAUD       9600    // baud rate of DFPlayer
#define I2C_CLKRATE     400000  // I2C clock rate in Hz

// ===================================================================================
// User Interface
// ===================================================================================
#define KEY_NEXT        552     // ADC value when NEXT button is pressed
#define KEY_OK          712     // ADC value when OK button is pressed
#define KEY_PREV        790     // ADC value when PREV button is pressed

#define POTI_HYST       8       // hysteresis of volume potentiometer (ADC steps)
#define VOL_MAX         30      // volume at right stop of potentiometer (max 30)

#define OLED_BRIGHT     127     // OLED contrast in normal operation (0..255)
#define OLED_DIMM       50      // OLED contrast on error and empty battery (0..255)

// ===================================================================================
// Battery
// ===================================================================================
#define BAT_VREF        1100    // bandgap voltage of ATtiny85 in mV (calibrate!)
#define BAT_EMPTY       3200    // battery voltage at 0% in mV
#define BAT_FULL        4100    // battery voltage at 100% in mV
#define BAT_RESUME      10      // battery level in % to resume after empty battery
#define BAT_INTERVAL    40      // time between battery measurements in seconds

// ===================================================================================
// Player
// ===================================================================================
#define EEPROM_SAVE     1       // 1: remember last folder and file in EEPROM
#define DF_FINISH_GUARD 1000    // ignore 'track finished' within this time (ms) after start
