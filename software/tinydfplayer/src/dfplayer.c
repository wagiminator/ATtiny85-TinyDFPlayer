// ===================================================================================
// DFPlayer Mini MP3 Module Functions                                         * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "dfplayer.h"

uint16_t DF_param;                                // parameter of last received message
static uint8_t DF_buf[10];                        // buffer for incoming frame
static uint8_t DF_ptr;                            // number of bytes in buffer

// Send command with 16-bit parameter
void DF_command(uint8_t cmd, uint16_t par) {
  uint16_t sum = -(0xFF + 0x06 + cmd + (par >> 8) + (par & 0xFF)); // checksum
  UART_write(0x7E);                               // start byte
  UART_write(0xFF);                               // version
  UART_write(0x06);                               // length
  UART_write(cmd);                                // command
  UART_write(0x00);                               // no feedback
  UART_write(par >> 8);                           // parameter high byte
  UART_write(par);                                // parameter low byte
  UART_write(sum >> 8);                           // checksum high byte
  UART_write(sum);                                // checksum low byte
  UART_write(0xEF);                               // end byte
  DLY_ms(DF_CMD_DELAY);                           // give the module some time
}

// Check for incoming message, return command byte (0: no complete message)
uint8_t DF_receive(void) {
  while(UART_available()) {                       // all received bytes
    uint8_t c = UART_read();                      // read next byte
    if(!DF_ptr && (c != 0x7E)) continue;          // wait for start byte
    DF_buf[DF_ptr++] = c;                         // store byte
    if(DF_ptr == 10) {                            // frame complete?
      DF_ptr = 0;                                 // next frame
      uint16_t sum = 0;                           // calculate checksum
      for(uint8_t i=1; i<7; i++) sum += DF_buf[i];
      sum += ((uint16_t)DF_buf[7] << 8) | DF_buf[8];
      if( (DF_buf[1] == 0xFF) && (DF_buf[2] == 0x06) && (DF_buf[9] == 0xEF) && !sum ) {
        DF_param = ((uint16_t)DF_buf[5] << 8) | DF_buf[6];
        return DF_buf[3];                         // valid frame: return command
      }
    }
  }
  return 0;                                       // no complete message
}

// Send query and return answer (0: error or timeout); one retry after timeout
uint16_t DF_query(uint8_t cmd, uint16_t par) {
  for(uint8_t tries=2; tries; tries--) {
    DF_command(cmd, par);                         // send query
    for(uint16_t t=DF_TIMEOUT; t; t--) {          // wait for answer
      uint8_t msg = DF_receive();
      if(msg == cmd)          return DF_param;    // got answer
      if(msg == DF_MSG_ERROR) return 0;           // module reports error
      DLY_ms(1);
    }
  }
  return 0;                                       // timeout
}

// Wait until module is ready; return devices online (0: timeout)
uint8_t DF_init(void) {
  for(uint16_t t=DF_INIT_TIME; t; t--) {          // wait for ready message
    if(DF_receive() == DF_MSG_ONLINE) {
      DLY_ms(DF_READY_DELAY);                     // give module some more time
      return DF_param;                            // return devices online
    }
    DLY_ms(1);
  }
  return 0;                                       // timeout
}
