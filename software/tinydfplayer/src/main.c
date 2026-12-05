// ===================================================================================
// Project:   TinyDFPlayer - MP3-Player based on ATtiny85 and DFPlayer Mini
// Version:   v2.0
// Year:      2026
// Author:    Stefan Wagner
// Github:    https://github.com/wagiminator
// EasyEDA:   https://easyeda.com/wagiminator
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// ===================================================================================
//
// Description:
// ------------
// ATtiny85 controlled and LiPo battery powered MP3 player using the DFPlayer Mini
// module, an I2C OLED, a volume potentiometer and three buttons. The firmware uses
// the folder-play function of the DFPlayer (folders 01..99 with files 001..255).
// The last folder and file are stored in the EEPROM and resumed after power-up.
//
//                                  +-\/-+
// Buttons (ADC0) ----------- PB5  1|°   |8  Vcc
// Poti (ADC3) -------------- PB3  2|    |7  PB2 ------------- OLED SCL
// DFPlayer TX (RXD) -------- PB4  3|    |6  PB1 (OC0B) ------ DFPlayer RX (TXD)
//                            GND  4|    |5  PB0 ------------- OLED SDA
//                                  +----+
//
// The RESET pin is used as an analog input for the buttons. It does not need to be
// disabled, as the voltage never falls below 40% of Vcc.
//
// Operating Instructions:
// -----------------------
// Switch on the device with the power switch. The NEXT button plays the next file in
// the current folder, the PREV button switches to the next folder. The OK button
// toggles between pause and play. The wheel potentiometer sets the volume. When the
// end of a file is reached, the next file of the same folder is played. After the
// last file of a folder the first one follows.
//
// Compilation Instructions:
// -------------------------
// - Adjust the settings in config.h if necessary.
// - Make sure GCC toolchain (gcc-avr, avr-libc) and avrdude are installed.
// - Connect an ISP programmer (e.g. USBasp) to the ICSP header of the device.
// - Run 'make fuses' once and then 'make flash'.
// - Fuses: 8MHz internal oscillator, BOD 2.7V, EEPROM preserved through chip erase
//   (lfuse 0xE2, hfuse 0xD5, efuse 0xFF).


// ===================================================================================
// Libraries, Definitions and Macros
// ===================================================================================
#include <avr/pgmspace.h>       // for strings in flash
#include "../config.h"          // user configurations
#include "system.h"             // for system functions
#include "gpio.h"               // for GPIO and ADC functions
#include "millis.h"             // for millis counter (Timer1)
#include "uart_soft.h"          // for serial connection to DFPlayer (Timer0)
#include "dfplayer.h"           // for DFPlayer functions
#include "ssd1306_txt.h"        // for OLED text functions

// Parameter checks
#if VOL_MAX > 30
  #error VOL_MAX must not exceed 30
#endif
#if !((KEY_NEXT < KEY_OK) && (KEY_OK < KEY_PREV) && (KEY_PREV < 1000))
  #error KEY values must be in ascending order NEXT < OK < PREV < 1000
#endif

// Key thresholds (half-way between the ADC values)
#define KEY_LIMIT_NEXT  (KEY_NEXT - (KEY_OK - KEY_NEXT) / 2)  // lower limit for NEXT
#define KEY_LIMIT_OK    ((KEY_NEXT + KEY_OK) / 2)              // lower limit for OK
#define KEY_LIMIT_PREV  ((KEY_OK + KEY_PREV) / 2)              // lower limit for PREV
#define KEY_LIMIT_NONE  ((KEY_PREV + 1023) / 2)                // lower limit for none

// Key codes
enum { KEY_NONE = 0, KEY_PRESSED_NEXT, KEY_PRESSED_OK, KEY_PRESSED_PREV };

// EEPROM addresses (same layout as in firmware v1.x)
#define EE_ADDR_ID      0       // identifier
#define EE_ADDR_FILE    1       // last file
#define EE_ADDR_FOLDER  2       // last folder
#define EE_ID           55      // identifier value

// Loop period in ms
#define LOOP_TIME       20

// Text strings stored in flash
const char TXT_HEADER[] PROGMEM = "-( Tiny MP3 Player )-";
const char TXT_START[]  PROGMEM = "Starting...";
const char TXT_ERROR1[] PROGMEM = "!!!     ERROR     !!!";
const char TXT_ERROR2[] PROGMEM = "Check SD-Card and";
const char TXT_ERROR3[] PROGMEM = "start again !";
const char TXT_EMPTY1[] PROGMEM = "!!! Battery empty !!!";
const char TXT_EMPTY2[] PROGMEM = "Please recharge !";
const char TXT_FOLDER[] PROGMEM = "Folder:    ";
const char TXT_FILE[]   PROGMEM = "File:      ";
const char TXT_OF[]     PROGMEM = " of ";
const char TXT_BAT[]    PROGMEM = "Bat:";
const char TXT_PERC[]   PROGMEM = "%   ";
const char TXT_PAUSE[]  PROGMEM = " < Pause >";
const char TXT_VOLUME[] PROGMEM = "Volume:";

// Global variables
uint8_t  folder  = 1;           // current folder
uint8_t  file    = 1;           // current file in current folder
uint8_t  folders;               // number of folders on SD card
uint8_t  files;                 // number of files in current folder
uint8_t  volume;                // current volume (0..VOL_MAX)
uint8_t  paused  = 1;           // 1: player is paused (or not started yet)
uint8_t  batlevel;              // battery level in percent
uint16_t potival;               // debounced value of potentiometer
uint32_t playtime;              // millis when current file was started

// ===================================================================================
// Analog Input Functions
// ===================================================================================

// Read average of 8 ADC samples of the given pin
uint16_t ADC_readPin(uint8_t pin) {
  uint16_t sum = 0;
  ADC_input(pin);                               // set pin as ADC input
  for(uint8_t i=8; i; i--) sum += ADC_read();   // sum up 8 samples
  return sum >> 3;                              // return average
}

// Read potentiometer and return volume (with hysteresis)
uint8_t POTI_getVolume(void) {
  uint16_t val = ADC_readPin(PIN_POTI);         // read potentiometer
  if((val > potival + POTI_HYST) || (val + POTI_HYST < potival)) potival = val;
  return (potival * (VOL_MAX + 1)) >> 10;       // scale to volume steps
}

// Read buttons and return key code
uint8_t KEY_read(void) {
  uint16_t val = ADC_readPin(PIN_KEYS);         // read voltage divider
  if(val >= KEY_LIMIT_NONE) return KEY_NONE;    // no button pressed
  if(val >= KEY_LIMIT_PREV) return KEY_PRESSED_PREV;
  if(val >= KEY_LIMIT_OK)   return KEY_PRESSED_OK;
  if(val >= KEY_LIMIT_NEXT) return KEY_PRESSED_NEXT;
  return KEY_NONE;                              // invalid value
}

// Measure supply voltage against bandgap and return battery level in percent
uint8_t BAT_read(void) {
  uint16_t sum = 0;
  ADC_input_VBG();                              // bandgap as input, VCC as reference
  DLY_ms(1);                                    // give bandgap time to settle
  ADC_read();                                   // discard first sample
  for(uint8_t i=8; i; i--) sum += ADC_read();   // sum up 8 samples
  uint16_t vcc = ((uint32_t)BAT_VREF * 1024 * 8) / sum; // calculate VCC in mV
  if(vcc <= BAT_EMPTY) return 0;                // battery empty
  if(vcc >= BAT_FULL)  return 100;              // battery full
  return ((uint32_t)(vcc - BAT_EMPTY) * 100) / (BAT_FULL - BAT_EMPTY);
}

// ===================================================================================
// Display Functions
// ===================================================================================

// Print string from flash
void OLED_printP(const char* p) {
  char c;
  while((c = pgm_read_byte(p++))) OLED_write(c);
}

// Print number with three digits and leading spaces
void OLED_printNum(uint8_t value) {
  OLED_printSegment(value, 3, 1, 0);
}

// Show a screen with up to three text lines (line 1 stays empty)
void OLED_screen(const char* l0, const char* l2, uint8_t x2, const char* l3) {
  OLED_clear();
  OLED_cursor(0, 0);  OLED_printP(l0);
  OLED_cursor(x2, 2); OLED_printP(l2);
  if(l3) {
    OLED_cursor(0, 3); OLED_printP(l3);
  }
}

// Update main screen; every line is overwritten completely, so no flicker
void OLED_update(void) {
  OLED_cursor(0, 0); OLED_printP(TXT_HEADER);
  OLED_cursor(0, 1); OLED_printP(TXT_FOLDER);
  OLED_printNum(folder); OLED_printP(TXT_OF); OLED_printNum(folders);
  OLED_cursor(0, 2); OLED_printP(TXT_FILE);
  OLED_printNum(file);   OLED_printP(TXT_OF); OLED_printNum(files);
  OLED_cursor(0, 3); OLED_printP(TXT_BAT);
  OLED_printNum(batlevel); OLED_printP(TXT_PERC);
  if(paused) OLED_printP(TXT_PAUSE);
  else {
    OLED_printP(TXT_VOLUME); OLED_printNum(volume);
  }
}

// ===================================================================================
// Player Functions
// ===================================================================================

// Show error screen and stop
void PLAYER_error(void) {
  OLED_screen(TXT_ERROR1, TXT_ERROR2, 0, TXT_ERROR3);
  OLED_contrast(OLED_DIMM);                     // dimm display
  DF_sleep();                                   // put DFPlayer to sleep
  INT_disable();                                // no wake-up
  SLEEP_set_PDOWN();                            // stop until switched off
  SLEEP_now();
  while(1);
}

// Select folder (or the next one with files) and get number of files
void PLAYER_setFolder(uint8_t newfolder) {
  for(uint8_t i=folders; i; i--, newfolder++) { // try each folder once
    if(!newfolder || (newfolder > folders)) newfolder = 1;
    files = DF_getFiles(newfolder);             // get number of files
    if(files) {                                 // folder with files found?
      folder = newfolder;                       // set as current folder
      return;
    }
  }
  PLAYER_error();                               // no folder with files
}

// Start playing the current file in the current folder
void PLAYER_start(void) {
  if(!file || (file > files)) file = 1;         // wrap around
  DF_play(folder, file);                        // start playing
  playtime = MIL_read();                        // remember start time
  paused = 0;                                   // player is playing
  #if EEPROM_SAVE > 0
  EEPROM_write(EE_ADDR_FILE,   file);           // store file and folder
  EEPROM_write(EE_ADDR_FOLDER, folder);         // (only changed bytes are written)
  #endif
  OLED_update();                                // update display
}

// Check battery, wait for recharging if empty
void PLAYER_checkBattery(void) {
  batlevel = BAT_read();                        // get battery level
  if(!batlevel) {                               // battery empty?
    if(!paused) DF_pause();                     // pause player
    OLED_contrast(OLED_DIMM);                   // dimm display
    OLED_screen(TXT_EMPTY1, TXT_EMPTY2, 15, NULL);
    do {
      uint32_t start = MIL_read();
      while(MIL_read() - start < 1000) SLEEP_now(); // check once per second
    } while(BAT_read() < BAT_RESUME);           // until recharged
    batlevel = BAT_read();
    OLED_contrast(OLED_BRIGHT);                 // normal brightness
    if(!paused) DF_resume();                    // continue playing
  }
}

// ===================================================================================
// Main Function
// ===================================================================================
int main(void) {
  // Setup
  #if OSC_CAL > 0
  HSI_CAL_write(OSC_CAL);                       // set calibrated oscillator value
  #endif
  CLK_init();                                   // set system clock
  PIN_disable(PIN_POTI);                        // disable digital input buffers
  PIN_disable(PIN_KEYS);                        // of analog pins
  ADC_init();                                   // init ADC, VCC as reference
  MIL_init();                                   // start millis counter (Timer1)
  UART_init();                                  // init serial connection (Timer0)
  SLEEP_set_IDLE();                             // timers keep running in sleep mode

  // Start screen
  OLED_init();                                  // init OLED
  OLED_contrast(OLED_BRIGHT);                   // set normal brightness
  OLED_clear();                                 // clear screen
  OLED_cursor(0, 0); OLED_printP(TXT_HEADER);
  OLED_cursor(0, 1); OLED_printP(TXT_START);

  // Start DFPlayer
  volume = POTI_getVolume();                    // read volume setting first
  DF_init();                                    // wait for DFPlayer to get ready
  folders = DF_getFolders();                    // get number of folders
  if(!folders) PLAYER_error();                  // no SD card or no folders
  DF_volume(volume);                            // set volume

  // Check battery
  PLAYER_checkBattery();

  // Get last folder and file from EEPROM
  #if EEPROM_SAVE > 0
  if(EEPROM_read(EE_ADDR_ID) == EE_ID) {
    file   = EEPROM_read(EE_ADDR_FILE);
    folder = EEPROM_read(EE_ADDR_FOLDER);
  }
  else EEPROM_write(EE_ADDR_ID, EE_ID);
  #endif

  // Start playing
  PLAYER_setFolder(folder);
  PLAYER_start();

  // Loop
  uint8_t  lastkey  = KEY_NONE;                 // key read in last loop
  uint8_t  keystate = KEY_NONE;                 // debounced key
  uint32_t looptime = MIL_read();               // start time of loop
  uint32_t battime  = looptime;                 // time of last battery check
  while(1) {
    // Wait for next loop period
    while(MIL_read() - looptime < LOOP_TIME) SLEEP_now();
    looptime = MIL_read();

    // Check messages of DFPlayer
    uint8_t msg;
    while((msg = DF_receive())) {
      if( (msg == DF_MSG_FINISHED) && !paused
       && (MIL_read() - playtime >= DF_FINISH_GUARD) ) {
        file++;                                 // play next file
        PLAYER_start();
      }
    }

    // Check volume
    uint8_t newvol = POTI_getVolume();
    if(newvol != volume) {
      volume = newvol;
      DF_volume(volume);
      OLED_update();
    }

    // Check buttons (key must be stable for two loops)
    uint8_t key = KEY_read();
    if((key == lastkey) && (key != keystate)) {
      keystate = key;
      switch(key) {
        case KEY_PRESSED_NEXT:                  // NEXT: next file
          file++;
          PLAYER_start();
          break;
        case KEY_PRESSED_PREV:                  // PREV: next folder
          PLAYER_setFolder(folder + 1);
          file = 1;
          PLAYER_start();
          break;
        case KEY_PRESSED_OK:                    // OK: pause / play
          paused = !paused;
          if(paused) DF_pause();
          else       DF_resume();
          OLED_update();
          break;
        default:
          break;
      }
    }
    lastkey = key;

    // Check battery every now and then
    if(MIL_read() - battime >= (uint32_t)BAT_INTERVAL * 1000) {
      battime = MIL_read();
      PLAYER_checkBattery();
      OLED_update();
    }
  }
}
