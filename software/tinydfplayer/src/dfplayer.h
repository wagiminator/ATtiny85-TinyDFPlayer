// ===================================================================================
// DFPlayer Mini MP3 Module Functions                                         * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// DF_init()                wait until module is ready, return devices online (0: timeout)
// DF_command(cmd,par)      send command (cmd) with 16-bit parameter (par)
// DF_query(cmd,par)        send query and return 16-bit answer (0: error or timeout)
// DF_receive()             check for incoming message, return its command byte (0: none),
//                          the parameter of the message is stored in DF_param
//
// DF_play(fo,fi)           play file (fi) 001..255 in folder (fo) 01..99
// DF_volume(v)             set volume (v) 0..30
// DF_pause()               pause playback
// DF_resume()              resume playback
// DF_sleep()               put module to sleep
// DF_getFolders()          query number of folders on the SD card
// DF_getFiles(fo)          query number of files in folder (fo)
//
// Messages returned by DF_receive():
// ----------------------------------
// DF_MSG_FINISHED          playback of a track from SD card has finished
// DF_MSG_ONLINE            module is ready, DF_param: devices online (bit 1: SD card)
// DF_MSG_ERROR             error (e.g. file not found), DF_param: error code
// DF_MSG_ACK               acknowledge (only if requested, not used here)
//
// Notes:
// ------
// - The module communicates via UART with 9600 baud 8N1. Each message is a frame of
//   10 bytes: 0x7E 0xFF 0x06 CMD FEEDBACK PAR_H PAR_L SUM_H SUM_L 0xEF. The checksum
//   is the 16-bit two's complement of the sum of bytes 1 to 6.
// - Commands are sent without feedback request. After each command the module needs
//   a short break (DF_CMD_DELAY).
// - After power-up the module initializes the SD card and then sends DF_MSG_ONLINE.
//   DF_init() waits for this message. No reset command is sent, as a reset during
//   the boot process of the module would follow later and disturb the first queries.
//   If the module is already running (e.g. after a reset of the MCU only), DF_init()
//   returns after DF_INIT_TIME and the module can be used anyway.
// - Only the UART_ functions (UART_init must be called before) and DLY_ms are used.
//
// References:
// -----------
// - DFPlayer Mini Wiki:    https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "uart_soft.h"                    // choose your UART library

// DFPlayer parameters
#define DF_CMD_DELAY          30          // break after each command in ms
#define DF_TIMEOUT            500         // timeout for answer of a query in ms
#define DF_INIT_TIME          4000        // max time for module to get ready in ms
#define DF_READY_DELAY        200         // extra delay after module is ready in ms

// DFPlayer commands
#define DF_CMD_VOLUME         0x06        // set volume (0..30)
#define DF_CMD_SLEEP          0x0A        // enter sleep mode
#define DF_CMD_RESET          0x0C        // reset module
#define DF_CMD_PLAY           0x0D        // play / resume
#define DF_CMD_PAUSE          0x0E        // pause
#define DF_CMD_FOLDER         0x0F        // play file in folder (par: folder << 8 | file)
#define DF_CMD_FILES          0x4E        // query number of files in folder (par: folder)
#define DF_CMD_FOLDERS        0x4F        // query number of folders

// DFPlayer messages
#define DF_MSG_FINISHED       0x3D        // track from SD card finished
#define DF_MSG_ONLINE         0x3F        // module ready, par: devices online
#define DF_MSG_ERROR          0x40        // error, par: error code
#define DF_MSG_ACK            0x41        // acknowledge

// DFPlayer functions
uint8_t  DF_init(void);                   // reset module and wait until ready
void     DF_command(uint8_t cmd, uint16_t par); // send command
uint16_t DF_query(uint8_t cmd, uint16_t par);   // send query, return answer
uint8_t  DF_receive(void);                // check for message, return command byte

extern uint16_t DF_param;                 // parameter of last received message

// DFPlayer macros
#define DF_play(fo,fi)        DF_command(DF_CMD_FOLDER, ((uint16_t)(fo) << 8) | (fi))
#define DF_volume(v)          DF_command(DF_CMD_VOLUME, v)
#define DF_pause()            DF_command(DF_CMD_PAUSE,  0)
#define DF_resume()           DF_command(DF_CMD_PLAY,   0)
#define DF_sleep()            DF_command(DF_CMD_SLEEP,  0)
#define DF_getFolders()       DF_query(DF_CMD_FOLDERS,  0)
#define DF_getFiles(fo)       DF_query(DF_CMD_FILES,   fo)

#ifdef __cplusplus
};
#endif
