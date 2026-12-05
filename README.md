# TinyDFPlayer - MP3-Player based on ATtiny85 and DFPlayerMini
ATtiny controlled and LiPo battery powered MP3-Player using the DFPlayerMini module featuring:
- Micro-SD-card slot
- Battery charging and protection circuit
- Battery level detection
- OLED display
- On/off switch
- Volume control
- Three push buttons to control the player
- Remembers the last track played after switching off (EEPROM)

You can directly connect a 3.7 V Li-Po battery and a 3 W / 4 Ohm speaker to the board.

- Project Video (YouTube): https://youtu.be/QYjr8UXhs8I
- Design Files (EasyEDA): https://easyeda.com/wagiminator/attiny85-tinydfplayer-smd

![pic1.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic1.jpg)

# Hardware
## DFPlayer Mini Module
The [DFPLayer Mini module](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299) is a serial MP3 module that offers the perfect built-in MP3 hardware decoding. It supports TF cards with FAT16 and FAT32 file systems. Music playback as well as other functions can be controlled by simple serial commands without cumbersome software implementation. The main features of the module are easy to use, stable and reliable functions.

## Battery Charger
For battery charging the [TP4056](https://datasheet.lcsc.com/szlcsc/1904031009_TPOWER-TP4056_C382139.pdf) is used. The TP4056 is a complete constant-current/constant-voltage linear charger for single cell lithium-ion batteries. The charge voltage is fixed at 4.2V and the charge current (max 1000mA) can be programmed externally with a single resistor (R6). The TP4056 automatically terminates the charge cycle when the charge current drops to 1/10th the programmed value after the final float voltage is reached. Other features include current monitor, under voltage lockout and automatic recharge. Charging is done via the built-in [Micro USB connector](https://aliexpress.com/wholesale?SearchText=micro+usb+2pin+dip).

## Battery Protection
For the battery protection (overcharge, overdischarge, overcurrent and short circuit protection) the [DW01A](https://datasheet.lcsc.com/szlcsc/1901091236_PUOLOP-DW01A_C351410.pdf) is used in combination with an [FS8205](https://datasheet.lcsc.com/szlcsc/Fortune-Semicon-FS8205_C32254.pdf) dual MOSFET. The DW01A is constantly measuring the voltage across the battery and the current flowing in (when charging) or coming out (when discharging). If something goes wrong it takes the battery out of the circuit by closing the MOSFET which acts like a switch between the negative side of the battery (B-) and ground. The overcurrent protection works by comparing the voltage drop across the MOSFET with the internal 150mV reference of the DW01A. As the RDS(on) of one FS8205 is around 2x25mOhm, the DW01A will close the MOSFET at 150mV/50mOhm = 3A.

## User Interface
The user interface utilizes three buttons, a wheel potentiometer and a [128x64 pixels OLED display](http://aliexpress.com/wholesale?SearchText=128+64+0.96+oled+new+4pin). An [ATtiny85](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-2586-AVR-8-bit-Microcontroller-ATtiny25-ATtiny45-ATtiny85_Datasheet.pdf) microcontroller brings it all together.

# Building Instructions
## Calibrating ATtiny85's Internal Oscillator
Error-free serial communication with the DFPlayer module requires precise timing. Usually the internal oscillator of the ATtiny85 used for this is sufficiently accurate (at least I haven't had any problems so far). However, the serial communication may not work due to an imprecise oscillator. It is therefore recommended to calibrate it manually. There are numerous instructions on how to do this on the [Internet](http://ernstc.dk/arduino/tinytuner.html). Alternatively, the [TinyICOC](https://github.com/wagiminator/ATtiny84-TinyICOC) or the [TinyCalibrator](https://github.com/wagiminator/ATtiny84-TinyCalibrator) can be used for this. The OSCCAL value found this way is entered as OSC_CAL in config.h, the firmware then writes it to the OSCCAL register at startup.

## Building the TinyDFPlayer
Solder all of the components onto the circuit board. Connect a 3.7 V Li-Po battery and a 3 W / 4 Ohm speaker to the corresponding pin headers.

![pic3.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic3.jpg)

If you want to use the 3D-printed case, first install a [70 * 40 mm speaker](https://aliexpress.com/wholesale?SearchText=speaker+4070) in the lower part of the housing and screw it in with 2.3 * 5 mm self-tapping screws. Place an approx. 1 cm thick piece of foam behind the speaker, which fits tightly against the outer walls of the housing. This improves the sound quality significantly and separates the battery from the speaker. Then place the battery. Click the upper part of the housing on the lower part and screw on the TinyDFPlayer Board with 2.3 * 5 mm self-tapping screws. Glue four rubber feet to the underside of the player.

![pic4.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic4.jpg)
![pic5.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic5.jpg)
![pic6.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic6.jpg)

# Firmware
The firmware v2.x is a complete rewrite in plain C for avr-gcc. It no longer needs any Arduino libraries and takes about 5 KB of flash and 200 bytes of static RAM (v1.2: 6.5 KB). Version 2.1 added a graphical user interface that uses the full resolution of the OLED, version 2.2 also shows the number of folders and files.

## Features
- Plays the MP3 files of the SD card with the folder-play function of the DFPlayer (folders 01..99, files 001..255).
- Plays the files of a folder one after the other in an endless loop, NEXT jumps to the next file, PREV to the next folder, OK pauses and resumes.
- Volume control with the wheel potentiometer (31 steps). The volume is read before the first file starts.
- Remembers the last folder and file in the EEPROM and continues there after switching on. The EEPROM layout is the same as in v1.x, so the position is kept when updating from an older version.
- Graphical user interface on the 128x64 OLED: play/pause symbol and battery level in the title bar, folder and file number in large 7-segment digits with the number of folders and files below the symbols, volume as a bar graph with one bar per step.
- Measures the battery voltage, pauses playback when the battery is empty and continues automatically after recharging.
- Robust communication with the DFPlayer: interrupt-driven full-duplex serial connection, checksum test of all messages, duplicate "track finished" messages are ignored, empty or missing folders are skipped.
- Shows an error message if no SD card or no folders are found.

![TinyDFPlayer_screens.png](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_screens.png)

## Structure
The structure follows the [MCU Templates](https://github.com/wagiminator/MCU-Templates).

|File|Content|
|:-|:-|
|config.h|central configuration: pins, calibration, button values, battery thresholds, options|
|makefile|build and upload with avr-gcc and avrdude|
|platformio.ini / tinydfplayer.ino|build with PlatformIO or the Arduino IDE (ATTinyCore)|
|src/main.c|application: player control, display, buttons, potentiometer, battery|
|src/dfplayer.c|DFPlayer Mini protocol: commands, queries, incoming messages|
|src/uart_soft.c|interrupt-driven full-duplex software UART (Timer0, OC0B, pin change interrupt)|
|src/millis.c|1 ms system tick (Timer1)|
|src/ssd1306_page.c|SSD1306 OLED graphics with page rendering: rectangles, bitmaps, 5x8 font, 13x32 7-segment digits|
|src/i2c_soft.c|software I2C master for the OLED|
|src/system.h, src/gpio.h|clock, delays, sleep, EEPROM, GPIO and ADC macros for the ATtiny25/45/85|

## How the Firmware Works
**The serial connection.** The DFPlayer is controlled via a serial connection with 9600 baud. The ATtiny85 has no hardware UART, so it is done in software, but completely interrupt-driven. Timer0 runs freely at 1 MHz; one bit takes 104 timer ticks (-0.16%). For sending, the compare match B unit switches pin OC0B (PB1) by hardware exactly at the beginning of each bit, the interrupt only prepares the next bit and moves the compare value on by one bit time. The bit timing is therefore free of jitter, regardless of what else is going on. For receiving, a pin change interrupt detects the falling edge of the start bit on PB4, after that compare match A samples each bit in its middle. The received bytes end up in a ring buffer of 32 bytes. Both directions work at the same time. This matters because the DFPlayer sends its messages whenever it wants, e.g. when a file has finished, which can be in the middle of a command or a display update. In the simulator, the reception still worked with a baud rate deviation of 4% in both directions.

**The DFPlayer protocol.** Each message is a frame of ten bytes (start byte, version, length, command, feedback flag, 16-bit parameter, 16-bit checksum, end byte). The firmware sends its commands without requesting a feedback and gives the module 30 ms after each command. Queries (number of folders, number of files in a folder) wait up to 500 ms for the matching answer and are repeated once after a timeout. Only answers with the same command code are accepted, so a "track finished" message that arrives in between can't be mistaken for an answer. Incoming frames are only accepted with correct framing and checksum.

**Starting up.** After switching on, the DFPlayer initializes the SD card and then reports that it is ready. The firmware waits for this message (up to 4 seconds) instead of sending a reset command: a reset that the module receives while it is still booting would be carried out later and disturb the first queries. If the message does not come (e.g. after a reset of the ATtiny only, while the module keeps running), the firmware just continues after the timeout. Then it asks for the number of folders, sets the volume, reads the last position from the EEPROM and starts playing.

**Playing.** When a file has finished, the DFPlayer sends a "track finished" message and the firmware starts the next file of the same folder; after the last file the first one follows. Many DFPlayer modules send this message twice. The second message would skip a file, so "track finished" messages within one second after a file was started are ignored. When switching to a folder, its number of files is queried. Folders without files, or folders that do not exist although the module counts them, are skipped.

**Timing and sleep.** Timer1 generates a 1 ms system tick in CTC mode. The main loop runs every 20 ms: it handles the messages of the DFPlayer, reads the potentiometer and the buttons and checks the battery every 40 seconds. In between, the ATtiny sleeps in IDLE mode, from which every interrupt (system tick, serial connection) wakes it up immediately. POWER-DOWN is not possible, as Timer0 has to keep running for the serial connection. Compared to the DFPlayer and the OLED, the ATtiny's share of the current consumption is small anyway.

**Display.** A frame buffer for the 128x64 OLED would need 1 KB, twice the RAM of the ATtiny85. The screen is therefore rendered page by page: the SSD1306 organizes its memory in eight pages of 8 pixel rows each. For every page, a 128-byte buffer is cleared, the drawing function of the screen is called and the page is sent via I2C. All drawing functions (rectangles, bitmaps, characters, 7-segment digits) only change the pixels that lie on the current page, so elements can be placed at any position, also across page borders. A complete screen takes about 50 ms and is only drawn when something has changed. The upper 16 pixel rows of the display are yellow, the rest is blue: the title bar with play/pause symbol, title and battery level lies in the yellow part, the folder number (left) and the file number (right) are shown in the blue part with the 13x32 7-segment font of the MCU Templates, each next to a symbol with the total number of folders or files below it. At the bottom follows the volume with one bar per step. File numbers above 99 are shown with three digits; symbol and total then move a little to the left. The fonts, symbols and texts are stored in the flash memory.

**Buttons and potentiometer.** The three buttons pull the RESET pin (PB5) down via the resistor chain R9..R11 against the pull-up resistor R1 (and the internal pull-up of the RESET pin), so each button gives a different voltage. The voltage never falls below 40% of VCC, so the pin keeps its reset function and can still be read by the ADC. The firmware averages eight ADC samples and compares the result with thresholds half-way between the values of the buttons (config.h). A button only counts if it gives the same result in two successive loops (20 ms apart); the action takes place once when the button is pressed. The potentiometer is also averaged over eight samples, gets a hysteresis of 8 ADC steps and is scaled to the volume range 0..30.

**Battery.** The ATtiny85 is powered directly from the battery. To measure its voltage, the internal 1.1 V bandgap reference is measured with VCC as reference: VCC = 1.1 V * 1024 / ADC value. 3.2 V count as 0%, 4.1 V as 100%. When the battery is empty, playback is paused, the display is dimmed and shows a message. As soon as the battery level reaches 10% again (charging via USB), playback continues.

**EEPROM.** Address 0 holds the identifier 55, address 1 the last file and address 2 the last folder, exactly like in firmware v1.x. Only changed bytes are written. Since the EESAVE fuse is set, the EEPROM is preserved when new firmware is uploaded.

## Configuration
All settings are collected in [config.h](https://github.com/wagiminator/ATtiny85-TinyDFPlayer/blob/master/software/tinydfplayer/config.h) next to the makefile:

|Setting|Default|Description|
|:-|:-|:-|
|PIN_SDA, PIN_SCL|PB0, PB2|I2C connection to the OLED|
|PIN_TXD, PIN_RXD|PB1, PB4|serial connection to the DFPlayer (PIN_TXD must be PB1 = OC0B)|
|PIN_POTI, PIN_KEYS|PB3, PB5|volume potentiometer and button voltage divider (analog inputs)|
|OSC_CAL|0|calibrated OSCCAL value of the internal oscillator, 0: use factory value|
|UART_BAUD|9600|baud rate of the DFPlayer|
|I2C_CLKRATE|400000|I2C clock rate in Hz|
|KEY_NEXT, KEY_OK, KEY_PREV|552, 712, 790|ADC values of the pressed buttons|
|POTI_HYST|8|hysteresis of the potentiometer in ADC steps|
|VOL_MAX|30|volume at the right stop of the potentiometer (max 30)|
|OLED_BRIGHT, OLED_DIMM|127, 50|OLED contrast in normal operation and on error or empty battery|
|BAT_VREF|1100|bandgap voltage of the ATtiny85 in mV (calibrate for an accurate battery display)|
|BAT_EMPTY, BAT_FULL|3200, 4100|battery voltage in mV at 0% and 100%|
|BAT_RESUME|10|battery level in % at which playback continues after an empty battery|
|BAT_INTERVAL|40|time between battery measurements in seconds|
|EEPROM_SAVE|1|1: remember the last folder and file in the EEPROM|
|DF_FINISH_GUARD|1000|"track finished" messages within this time (ms) after starting a file are ignored|

The bandgap voltage of the ATtiny85 varies between 1.0 V and 1.2 V. For an accurate battery display, measure VCC with a multimeter, compare it with the value calculated by the firmware and adjust BAT_VREF accordingly (BAT_VREF = 1100 * real voltage / displayed voltage).

## Installing the Firmware
An AVR ISP programmer (USBasp or USBtinyISP) is required to flash the firmware. Suitable programmers to build yourself can be found in the [AVR-Programmer](https://github.com/wagiminator/AVR-Programmer) repository, otherwise a cheap [USBasp](https://aliexpress.com/wholesale?SearchText=usbasp) does the job as well. Connect the programmer to the PC via USB and to the ICSP header of the TinyDFPlayer.

The precompiled firmware is [software/tinydfplayer/bin/tinydfplayer.hex](https://github.com/wagiminator/ATtiny85-TinyDFPlayer/raw/master/software/tinydfplayer/bin/tinydfplayer.hex). The fuses are:

|Fuse|Value|Meaning|
|:-|:-|:-|
|low|0xE2|internal 8 MHz RC oscillator, no clock divider|
|high|0xD5|ISP enabled, EEPROM preserved through chip erase, brown-out detection at 2.7 V|
|extended|0xFF|no self-programming|

Compared to firmware v1.x, only the high fuse has changed (0xD7 -> 0xD5): the brown-out detection keeps the ATtiny in reset below 2.7 V, so it can't write wrong values to the EEPROM when the battery is nearly empty. At 8 MHz, the ATtiny85 needs at least 2.7 V anyway.

### Uploading in the Web Browser
The easiest way: open the [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/) in Chrome, Edge or Opera on a desktop computer. Nothing needs to be installed.
- Connect the programmer to the PC and to the TinyDFPlayer, click "Choose programmer" and select it.
- Click "Read chip info", then set the fuses to low 0xE2, high 0xD5, extended 0xFF and click "Write changed fuses".
- Open tinydfplayer.hex and click "Flash firmware".

### Uploading with the Python Tool avrprog
[avrprog.py](https://github.com/wagiminator/MCU-Flash-Tools/blob/main/avrprog.py) from the [MCU-Flash-Tools](https://github.com/wagiminator/MCU-Flash-Tools) is a small single-file tool for USBasp and USBtinyISP that detects the programmer and the chip automatically. Download it, install PyUSB (`pip install pyusb`) and run:
```
python3 avrprog.py -f tinydfplayer.hex -l 0xe2 -H 0xd5 -E 0xff
```
Linux users need a udev rule for the programmer first, see the [avrprog description](https://github.com/wagiminator/MCU-Flash-Tools#avrprog).

### Uploading with avrdude
- Make sure you have installed [avrdude](https://learn.adafruit.com/usbtinyisp/avrdude).
- Open a terminal and navigate to the folder software/tinydfplayer/bin.
- Execute the following command (if necessary replace "usbasp" with the programmer you use):
  ```
  avrdude -c usbasp -p t85 -U lfuse:w:0xe2:m -U hfuse:w:0xd5:m -U efuse:w:0xff:m -U flash:w:tinydfplayer.hex
  ```

### Compiling and Uploading with the Makefile
- Install the toolchain: `sudo apt install build-essential gcc-avr avr-libc avrdude`
- Adjust config.h if necessary.
- Open a terminal in the folder software/tinydfplayer.
- Run `make fuses` once, then `make flash` (use `PROGRMR=...` for another programmer, e.g. `make flash PROGRMR=usbtiny`).

### Compiling and Uploading with the Arduino IDE
- Install [ATTinyCore](https://github.com/SpenceKonde/ATTinyCore). No further libraries are needed.
- Open software/tinydfplayer/tinydfplayer.ino.
- Select board "ATtiny25/45/85 (No bootloader)", chip "ATtiny85", clock "8 MHz (internal)", B.O.D. "B.O.D. Enabled (2.7v)", "Save EEPROM: EEPROM retained" and the programmer "USBasp (ATTinyCore)".
- Run "Burn Bootloader" once to set the fuses, then "Upload Using Programmer".

### Compiling and Uploading with PlatformIO
- Open the folder software/tinydfplayer in PlatformIO.
- Run `pio run -t fuses` once, then `pio run -t upload`.

# Operating Instructions
## Preparing the SD-Card
Micro SD cards (TF cards) with a maximum of 32 GB are supported. The card should be formatted in the FAT32 file system. The firmware is written for the folder-play function of the DFPlayer. This means you have to create folders named 01, 02, 03, ... in the  SD card root and inside the folders you have to name the audio files 001.mp3, 002.mp3, ... The maximum number of folders is 99 and the maximum number of files per folder is 255. Don't leave gaps in the folders or file numbers. After the three-digit number of the MP3 files, the title name can be added for better identification, e.g. "003_MySong.mp3". Note that the title names cannot be read out and transmitted by the MiniDFPlayer module, so unfortunately it is not possible to display the title names.

There must not be any unnecessary files on the SD card, such as those stored there by MacOS (e.g. Spotlight). Better take Linux or Windows to write to the SD card. Under MacOS you can try to clean up with the following command:

```
$ dot_clean /Volumes/SD-Card
```

Insert the SD card into the corresponding slot of the DFPlayer Mini module.

## Operating the TinyDFPlayer
The device is switched on with the power switch. The display shows "Starting..." until the DFPlayer has read the SD card (one to four seconds), then the player continues with the folder and file that were played last.

|Control|Function|
|:-|:-|
|PREV (left button)|switch to the next folder and play its first file (after the last folder the first one follows)|
|OK (middle button)|pause / resume playback|
|NEXT (right button)|play the next file of the current folder (after the last file the first one follows)|
|VOLUME (wheel)|set the volume (0..30)|

Note that, as in the original firmware, the PREV button switches to the *next folder* and not back. When a file has finished, the next file of the same folder is played. All necessary information is displayed on the OLED:

|Area|Content|
|:-|:-|
|title bar (yellow)|play or pause symbol, title, battery level (four segments)|
|left|folder symbol with the number of folders below it, current folder in large digits|
|right|note symbol with the number of files in the folder below it, current file in large digits|
|bottom|volume as bar graph (one bar per step) and number|

If the SD card is missing, can't be read or has no folders, the display shows "ERROR - Check SD-Card and start again !". The firmware then stops; switch the device off, check the SD card and switch it on again. When the battery is empty, playback is paused and the display shows "Battery empty - Please recharge !". To charge the battery, connect a 5V power supply via the micro USB port (the red LED lights up while charging, the blue one when the battery is full). Playback continues automatically as soon as the battery is charged to 10%.

![pic2.jpg](https://raw.githubusercontent.com/wagiminator/ATtiny85-TinyDFPlayer/master/documentation/TinyDFPlayer_pic2.jpg)

# References, Links and Notes
- [DFPlayer Mini Wiki (DFRobot)](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299): module, serial protocol and commands
- [ATtiny25/45/85 Datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-2586-AVR-8-bit-Microcontroller-ATtiny25-ATtiny45-ATtiny85_Datasheet.pdf)
- [SSD1306 Datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- [TP4056 Datasheet](https://datasheet.lcsc.com/szlcsc/1904031009_TPOWER-TP4056_C382139.pdf), [DW01A Datasheet](https://datasheet.lcsc.com/szlcsc/1901091236_PUOLOP-DW01A_C351410.pdf)
- [MCU Templates](https://github.com/wagiminator/MCU-Templates): code base and style of the firmware
- [MCU Flash Tools](https://github.com/wagiminator/MCU-Flash-Tools) and [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/)
- [AVR-Programmer](https://github.com/wagiminator/AVR-Programmer): ISP programmers to build yourself
- [TinyCalibrator](https://github.com/wagiminator/ATtiny84-TinyCalibrator) and [TinyICOC](https://github.com/wagiminator/ATtiny84-TinyICOC): oscillator calibration
- Firmware v1.x was based on [DFRobotDFPlayerMini](https://github.com/DFRobot/DFRobotDFPlayerMini), [Tiny4kOLED](https://github.com/datacute/Tiny4kOLED) and [TinyI2CMaster](https://github.com/technoblogy/tiny-i2c). Firmware v2.x no longer uses them; the fonts of the OLED functions are taken from [ssd1306_txt](https://github.com/wagiminator/MCU-Templates/tree/main/Libraries/gcc) of the MCU Templates (which in turn credits Neven Boyanov, Stephen Denne and David Johnson-Davies).
- The older firmware versions are available in the [Git history](https://github.com/wagiminator/ATtiny85-TinyDFPlayer/commits/master) of this repository.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License. 
(http://creativecommons.org/licenses/by-sa/3.0/)
