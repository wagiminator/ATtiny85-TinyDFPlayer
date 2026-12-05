// ===================================================================================
// SSD1306 I2C OLED Page Rendering Functions                                  * v1.0 *
// ===================================================================================
//
// Graphics functions for a 128x64 SSD1306 OLED without a frame buffer. The screen is
// rendered page by page (8 pixel rows each) in a 128-byte buffer: OLED_render(fn)
// calls the drawing function (fn) once for each of the eight pages, the drawing
// functions only change the pixels of the current page, then the page is sent.
//
// Functions available:
// --------------------
// OLED_init()                    Init OLED (128x64, horizontal addressing mode)
// OLED_display(v)                Switch display on/off (0: display off, 1: display on)
// OLED_contrast(v)               Set OLED contrast (0-255)
// OLED_render(fn)                Render and send screen, calls drawing function (fn) per page
//
// Drawing functions (only to be called from the drawing function of OLED_render):
// --------------------------------------------------------------------------------
// OLED_fillRect(x,y,w,h)         Set pixels of filled rectangle at (x,y), width (w), height (h)
// OLED_drawBitmap(x,y,w,h,*p)    Draw bitmap (*p) in flash at (x,y), width (w), height (h)
// OLED_drawChar(x,y,c)           Draw character (c) with 5x8 font at (x,y)
// OLED_print(x,y,*s)             Draw string (*s) in flash at (x,y), returns x after string
// OLED_drawDigit(x,y,d)          Draw digit (d) with 13x32 7-segment font at (x,y)
// OLED_textWidth(n)              Width in pixels of a string with (n) characters
//
// Notes:
// ------
// - Coordinates can be anywhere on the screen, they do not have to be aligned to pages.
//   Pixels outside the screen are clipped.
// - Bitmaps are stored in flash (PROGMEM) in the native format of the SSD1306: rows of
//   8 pixels height (LSB on top), each row (w) bytes wide. The height (h) of a bitmap
//   must be a multiple of 8.
// - Characters are 5 pixels wide plus 1 pixel spacing, 7-segment digits 13 pixels wide.
// - The I2C functions must be initialized before OLED_init() is called, unless
//   OLED_INIT_I2C is set.
// - The 5x8 font and the 7-segment font are taken from ssd1306_txt of the MCU Templates.
//
// References:
// -----------
// - Neven Boyanov:         https://github.com/tinusaur/ssd1306xled
// - Stephen Denne:         https://github.com/datacute/Tiny4kOLED
// - SSD1306 Datasheet:     https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "i2c_soft.h"                     // choose your I2C library

// OLED definitions
#define OLED_ADDR         0x3C            // OLED I2C device address
#define OLED_BOOT_TIME    50              // OLED boot up time in milliseconds
#define OLED_INIT_I2C     1               // 1: init I2C with OLED_init()
#define OLED_XFLIP        1               // 1: flip screen in X-direction with OLED_init()
#define OLED_YFLIP        1               // 1: flip screen in Y-direction with OLED_init()

// OLED geometry (fixed)
#define OLED_WIDTH        128             // OLED width in pixels
#define OLED_HEIGHT       64              // OLED height in pixels
#define OLED_PAGES        (OLED_HEIGHT / 8) // number of pages

// OLED functions
void OLED_init(void);                     // init OLED
void OLED_display(uint8_t val);           // switch display on/off
void OLED_contrast(uint8_t val);          // set contrast
void OLED_render(void (*draw)(void));     // render and send screen page by page

// Drawing functions (for the current page)
void OLED_fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void OLED_drawBitmap(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t* bmp);
void OLED_drawChar(uint8_t x, uint8_t y, char c);
uint8_t OLED_print(uint8_t x, uint8_t y, const char* str);
void OLED_drawDigit(uint8_t x, uint8_t y, uint8_t d);

#define OLED_textWidth(n) ((n) * 6 - 1)   // width of (n) characters in pixels

#ifdef __cplusplus
};
#endif
