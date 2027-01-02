# RP2040Synth

## Description

A Fractional N synthesiser controller based on the RP2040 processor.  This currently supports the following types of synthesiser chip.

MAX2870, ADF4350, ADF4351, ADF5355, LMX2594, LMX2595, LMX2582, LMX2592, LMX2820, CMT2119A

## Features

No special programming hardware or software required. 

Serial programming using the RP2040s built in USB serial port and standard boot loader. 

Settings are saved to EEPROM for automatic load on power on.

Support for FSK CW Identification for beacon use.

Supports Digi modes for Beacon Identification. The modes supported depend on the chip capabilities. Not all chips support all modes and there may be some limitations. Generally the newer, more complicated chips support more of the digi modes.   
 
A warning message will be displayed if the tone spacing is more than 1% in error. 

Supports GPS connection for the accurate timing required for Digi modes. 

Supports 10 different channels which can be selected by external switches. 

Supports External Key Input with independently configurable FSK Shift. 

Default register settings can be loaded for all synthesiser types to produce some initial RF output. This is often the hardest thing to do with a new chip type.

Supports use with an external frequency multiplier for the higher microwave bands. Allows frequency entry and display of the final output frequency. Adjusts FSK shifts to compensate for multiplication factor.  

Direct output frequency and phase detector frequency entry. Register values are calculated automatically.  

Direct data sheet parameter entry for 'fine tuning' the default settings. (Not available for CMT2119A, the available datasheet is very limited.)

Direct register entry for loading a configuration from another program.



## Requirements

This code should work on any RP2040 based board. Recommended is the RP2040 Zero which is very small and uses a USB-C connector. The original Raspberry Pi Pico can also be used but this board is physically larger.

![zero](https://github.com/g4eml/RP2040_Synth/assets/1881884/6ed413e0-6a1d-4815-857c-6fc8db470f17)  ![pico](https://github.com/g4eml/RP2040_Synth/assets/1881884/b280b334-cf92-4c51-b37b-627b331f48d3)


Suitable Synthesiser boards are available from Ebay, Amazon, Ali Express, SV1AFN etc. 


![ADF4351](https://github.com/g4eml/RP2040_Synth/assets/1881884/3eacdbbf-ae51-43bd-9b6d-3b69f2eebe77)  ![max2870](https://github.com/g4eml/RP2040_Synth/assets/1881884/94cc4c3b-1bc7-4b79-8cc2-5abb77e51a20)

![lmx2595](https://github.com/g4eml/RP2040_Synth/assets/1881884/57675dc3-57eb-4d40-87e9-84847eca80ed) ![SV1AFN](https://github.com/g4eml/RP2040_Synth/assets/1881884/6c4bbb31-debc-4be2-bb3c-899d4c1da64c)

If you wish to use the Digi modes you will also need a GPS module to provide the necessary accurate timing.  

![GPS](https://github.com/user-attachments/assets/53ceb650-0525-4138-a7ff-bff1f450c409)

## Connecting

All of the various synthesiser moduels use different connectors and pinouts. That makes it difficult to design a Suitable PCB. 

The simplest solution is just to solder wires directly to the RP2040 module and fit suitable plugs for the modules to the other end. Keep the wiring as short as possible. Probably no more than 100mm long. 

The power can be provided by the USB connector or 5V can be fed into the 5V pin of the module for stand alone operation. The 3V3 output from the module can be used to power the synthesiser if required. As with all synthesiser designs the power supply needs to be clean and well regulated. 

Wiring diagram for RP2040 Zero

![Connections](https://github.com/user-attachments/assets/0d4ceeed-c08f-4f58-9903-f303c243daff)


## Programming or updating the RP2040 (quick method)

This can be done either before or after the Pico has been connected, it makes no difference. Updating to a new firmware version is done the same way.   

1. Locate the latest compiled firmware file 'RP2040_Synth.uf2' which will be found here https://github.com/g4eml/RP2040_Synth/releases and save it to your desktop. 

2. Hold down the BOOTSEL button on the RP2040 module while connecting it to your PC using its USB port. The RP2040 should appear as a USB disk drive on your PC.

3. Copy the .uf2 file onto the USB drive. The RP2040 will recognise the file and immediately update its firmware and reboot.

4. Windows 10 and above should automatically load the necessary driver and allocate a Com Port to the RP2040.

Note:- Windows 7 or 8 will not automatically load the necessary driver and device mananger may show the device under Unknown Devices as 'Board CDC' or 'Pico'.
You can load the correct driver by running Zadig https://zadig.akeo.ie/  and allocating the USB Serial CDC driver to the device.
 
## Building your own version of the firmware (longer method and not normally required)

The RP2040 is programmed using the Arduino IDE with the Earl F. Philhower, III  RP2040 core. 

#### Installing the Arduino IDE

1. Download and Install the Arduino IDE 2.3.0 from here https://www.arduino.cc/en/software

2. Open the Arduino IDE and go to File/Preferences.

3. in the dialog enter the following URL in the 'Additional Boards Manager URLs' field: https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json

4. Hit OK to close the Dialog.

5. Go to Tools->Board->Board Manager in the IDE.

6. Type “RP2040” in the search box.

7. Locate the entry for 'Raspberry Pi Pico/RP2040 by Earle F. Philhower, III' and click 'Install'

### Installing the required library

1. From the Arduino IDE select (Tools > Manage Libraries)
2. Search for 'JTEncode' Scroll down to find the Etherkit JTEncode library by Jason Milldrum.
3. Click Install

#### Downloading the Software.

1. Download the latest released source code .zip file from https://github.com/g4eml/RP2040_Synth/releases

2. Save it to a convenient location and then unzip it. 

#### Programming the RP2040

1. Open the Arduino IDE and click File/Open

2. Navigate to the File RP2404Synth/RP2040Synth.ino (downloaded in the previous step) and click Open.

3. Select Tools and make the following settings.

   Board: "Waveshare RP2040 Zero"        (or whatever board you are using)

   Debug Level: "None"

   Debug Port: "Disabled"

   C++ Exceptions: "Disabled"

   Flash Size: "2Mb (no FS)"

   CPU Speed: "133MHz"

   IP/Bluetooth Stack: "IPV4 Only"

   Optimise: "Small (-Os)(standard)"

   RTTI: "Disabled"

   Stack Protection: "Disabled"

   Upload Method: "Default (UF2)"

   USB Stack: "Pico SDK"  

5. Connect the RP2040 to the USB port while holding down the BOOTSEL button. 

6. Click Sketch/Upload.

The Sketch should compile and upload automatically to the Pico. If the upload fails you may need to disconnect the board and then hold down the BOOTSEL button while reconnecting. 

## Connections

The pinout of the various Synthesiser modules tends to vary so it is difficult to give exact wiring diagrams. The RP2040 modules also have different pinouts.
Some chips take a lot of current so are best supplied from the USB 5V line using its own 3V3 regulator. The other chips can be powered from the 3V3 output of the RP2040. Power arrangements may need additional attention to minimise phase noise. 

The generic wiring instructions are as follows:-

| RP2040 | ADF435n | MAX2870 | LMXnnnn | CMT2119A | ADF5355 |
| :---:  |  :---:  |  :---:  |   :---: |  :---:   | :---:   |
|5V      |   N/C   |   N/C   |    5V   |   N/C    |   5V    |
|3V3     |   3V3   |   3V3   |   N/C   |   VDD    |  N/C    |
|GND     |   GND   |   GND   |   GND   |   GND    |  GND    |
|GPO3    |   CE    |   CE    |   CE    |   N/C    |   CE    |
|GPO4    |   MUX   |   MUX   |  MUXout |   N/C    |   MUX   |
|GPO5    |   LE    |   LE    |   CSB   |   N/C    |   LE    |
|GPO6    |   CLK   |   CLK   |   SCK   |  DATA    |   CLK   |
|GPO7    |   DAT   |   DATA  |   SDI   |   CLK    |   DAT   |

The firmware also supports the optional connection of a GPS module. This is used to accurately set the time, which is needed for the Digi modes. It is not needed for Local Oscillator or a CW only beacon. Any GPS module with a 3V3 output can be used. It needs to output NMEA data at 9600 Baud. One of the low cost NEO6M modules was used for development. 

| RP2040 | GPS Module |
| :---:  |    :---:   |
|GP0     |Rx          |
|GP1     |Tx          |

4 switches can be used to select the operating channel. (These are optional. If they are not used the power-up channel can be selected using the menu.)
The 4 inputs have internal pull up resistors to 3.3V. All that is needed is 4 switches to connect the pins to ground. 
Inverted logic is used. A grounded pin is read as a Logic 1. A floating pin is read as a logic 0.
For example, all pins left open circuit is read as channel 0. 

An external Morse Key can be connected between GP14 and Ground. This can be configured for FSK keying using the K Menu Option. 

| RP2040 | Function |
| :---:  |    :---:   |
|GP10    |Bit 0  Channel 1|
|GP11    |Bit 1  Channel 2|
|GP12    |Bit 2  Channel 4|
|GP13    |Bit 3  Channel 8|
|GP14    |External Key|

## Firmware description

By default on power up the firmware will immediately send the EEPROM saved register values to the sunthesiser chip.  If the CW ident feature is enabled the ident will begin. If a Digi mode is enabled the sequence will begin. Note that this will initially not be correctly timed. Once the GPS aquires its satellites the timing will synchronise. 

In normal use, for example as a Local oscillator or Beacon, that is all that is needed! 

To enter programming mode  (which you will need to do at least once) you need to connect to the USB serial port using a terminal program such as Putty or Terraterm. Pressing any key should result in the menu being displayed.

![Screenshot (112)](https://github.com/user-attachments/assets/1e3f835e-65b7-4d6e-8606-7d9504bda405)



### Commands
Commands are entered by a single key press. Text and numbers require a carriage return to enter. Pressing Question Mark will usually give more detailed help. 
Changes to registers and parameters will be applied immediatey so you should be able to observe the result of the change in real time. 

#### The first three Menu Items are common to all channels. 

T = Select Chip Type. Allows the Synthesiser chip type to be selected. Normally only needed the first time you configure the firmware. This will also clear all memories and reset them to the default settings. 

O = Set Reference Oscillator Frequency. Sets the Reference Oscillator Frequency. Enter the actual frequency of your reference including any frequency error. The firmware will attempt to adjust for this. 

N = Set Channel Number. Enter the channel number from 0 to 9. This channel will then be loaded and you can adjust the settings using the menu. This overrides the channel selected by any external switches. if you wish to use external switches to select a channel then you must change this setting to 255 before saving the EEPROM. A setting of 255 enables external channel selection. 

#### The following menu settings are applied to the currently selected channel. Each channel may have different settings. 

D = Restores the Default Register Values for chip. Sets default values to all registers. Tries to program a 10Mhz PFD and requests a frequency. After this your Synthesiser should start to output RF. 

P = Enter PFD Frequency. Set the required PFD frequency. The firmware will attempt to get as close as possible to the requested value but not all values can be achieved.

M = Set External Multiplier. If the Synthesiser is followed by a multiplier for higher frequencies this option allows you to specify the multiplcation factor. Final Multiplied Frequencies can then be entered and viewed. 

F = Enter Output Frequency. Set the required output frequency. The firmware will attempt to calculate the closest register values to achieve this. Changing the PFD may improve the result. 

C = Calculate and display frequency from current settings. The firmware will calculte the expected output frequency from the current register settings. Useful to check after youy make manual changes.

V = View / Enter Variables for Registers. Allows viewing or entry of parameters using the same names as defined in the chip datasheet. Press ? for a full list of the available parameter names. 

R = View / Enter Registers Directly in Hex. Allws direct entry of register values in Hexadecimal. Useful when transfering values calculated by another program. 

I = Configure CW Ident. Alows entry of CW Ident, CW Speed, Ident Period and FSK Shift.  A shift of -800Hz is a typical value. Ident period is only valid for a CW only configuration. If a digi mode is also enbled then the CW ident will be sent in between the digi idents. 

J = Configure Digi modes. The available modes are JT4 (A-G), Q65-15 (A-C), Q65-30 (A-D), JT65 (A-C) and PI4. The ADF4350, ADF4351 and MAX2870 are limited to JT4G and PI4. JT4 and JT65 allow entry of a 13 character free text message. This would normally be the Callsign and locator. Q65 is more restrictive and always requires a callsign and a 4 character locator. PI4 allows an 8 character message, normally the callsign. The Digi ident is sent every period (60 seconds for JT4 and JT65, 15 or 30 seconds for Q65), starting at the same time into the period as WSJT-X. If CW ident is also enabled the Digi ident and the CW ident are sent in alternate periods. PI4 follows the PI4 beacon standard: the message is sent at the start of every minute, the CW ident (if enabled) at 25 seconds, then carrier to the end of the minute. PI4 tones are at fixed offsets from the carrier, so no Tone 1 offset is needed. Accurate timing requires a GPS module to be connected.

K = Configure External Key. An External Morse key can be connected and used to frequency shift the signal. The FSK Shift can be entered and is separate from the CWID shift. 

G = View GPS NMEA data. This is used to test the GPS connection. when selected it will echo all GPS data to the screen. Press any key to exit this mode. 

S = Save Registers to EEPROM. Saves the current Synthesiser settings to EEPROM. They will then be automatically loaded on the next power cycle. You must do this at least once. On the CMT2119A you will also have the option to update the EEPROM on the chip itself. Having done this the chip should then power on and set itself to the saved frequency without needing to be connected to the RP2040. 

X = Exit Menu. Exits from the menu, re-initialises the Synthesiser and starts the CW Ident. 

## Licence

Copyright (C) 2024-2026 Colin Durbridge G4EML

RP2040Synth is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the [LICENSE](LICENSE) file for the full terms.

### Credits and third party software

- Q65 encoder (Arduino/RP2040Synth/src/Q65), extracted from the [WSJT-X](https://wsjt.sourceforge.io/) source code. Q65 codec (c) 2016, 2020 Nico Palermo IV3NWV. GPL v3 or later.
- [Etherkit JTEncode](https://github.com/etherkit/JTEncode) library, (c) Jason Milldrum. GPL v3 or later. It includes Reed-Solomon code (c) Phil Karn KA9Q, licensed under the LGPL.
- [Arduino-Pico](https://github.com/earlephilhower/arduino-pico) core by Earle F. Philhower III (LGPL), which includes the Raspberry Pi [Pico SDK](https://github.com/raspberrypi/pico-sdk) (BSD 3-Clause).
- PI4 encoder written from the [PI4 specification](https://rudius.net/oz2m/ngnb/pi4_.htm) by Bo Hansen OZ2M and Klaus von der Heide DJ5HG.

The manufacturers' datasheets in the Docs folder are the copyright of their respective owners and are not covered by this licence.
