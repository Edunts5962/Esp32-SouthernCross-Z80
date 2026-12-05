# Southern Cross Z80 Studio — ESP32-S3

[Français](README_FR.md) · [English HTML guide](docs/Guide_EN.html) · [Guide HTML français](docs/Guide_FR.html)

A standalone emulator of the Southern Cross Z80, designed by Craig Jones in 1992–1993 and introduced in Silicon Chip in August 1993. The Z80, ROM, RAM and peripherals are emulated on the ESP32-S3; the browser is a synchronised local control interface, not an external emulator. Developed with AI assistance alongside human design, integration and hardware testing.

<!-- southern-cross-gallery:start -->
## Project gallery

Photographs of the ES3C28P board and development captures. Click an image to enlarge it.

[![Hardware and home screen](docs/images/southern-cross/01-hardware.jpg)](docs/images/southern-cross/01-hardware.jpg)<br>**Hardware and home screen**<br>*Real touchscreen photograph*

| | |
| :---: | :---: |
| [![Sliding navigation menu](docs/images/southern-cross/02-sliding-menu.jpg)](docs/images/southern-cross/02-sliding-menu.jpg)<br>**Sliding navigation menu**<br>*Real touchscreen photograph* | [![Historical ROM selection](docs/images/southern-cross/03-rom-selection.jpg)](docs/images/southern-cross/03-rom-selection.jpg)<br>**Historical ROM selection**<br>*Real touchscreen photograph* |
| [![Original SCBUG serial monitor](docs/images/southern-cross/04-serial-monitor.jpg)](docs/images/southern-cross/04-serial-monitor.jpg)<br>**Original SCBUG serial monitor**<br>*Real touchscreen photograph* | [![Z80 debugger](docs/images/southern-cross/05-debugger.jpg)](docs/images/southern-cross/05-debugger.jpg)<br>**Z80 debugger**<br>*Real touchscreen photograph* |
| [![8 × 8 LED matrix](docs/images/southern-cross/06-led-matrix.jpg)](docs/images/southern-cross/06-led-matrix.jpg)<br>**8 × 8 LED matrix**<br>*Real touchscreen photograph* | [![Relay I/O laboratory](docs/images/southern-cross/07-relay-lab.jpg)](docs/images/southern-cross/07-relay-lab.jpg)<br>**Relay I/O laboratory**<br>*Real touchscreen photograph* |
| [![Virtual character LCD](docs/images/southern-cross/08-virtual-lcd.jpg)](docs/images/southern-cross/08-virtual-lcd.jpg)<br>**Virtual character LCD**<br>*Real touchscreen photograph* | [![Assembly editor and examples](docs/images/southern-cross/09-assembler.jpg)](docs/images/southern-cross/09-assembler.jpg)<br>**Assembly editor and examples**<br>*Real web interface photograph* |
| [![Academy — guided lessons](docs/images/southern-cross/10-academy.jpg)](docs/images/southern-cross/10-academy.jpg)<br>**Academy — guided lessons**<br>*Development capture with simulated data* | [![SD file manager](docs/images/southern-cross/11-sd-manager.jpg)](docs/images/southern-cross/11-sd-manager.jpg)<br>**SD file manager**<br>*Development capture with simulated data* |
| [![DS1216B real-time clock](docs/images/southern-cross/12-rtc.jpg)](docs/images/southern-cross/12-rtc.jpg)<br>**DS1216B real-time clock**<br>*Development capture with simulated data* |  |

The two small historical photographs within the home and navigation screens are masked as a redistribution-rights precaution. Development captures are not hardware test evidence; the SD file manager is illustrated by an earlier development capture. See [third-party notices](THIRD_PARTY_NOTICES.md).
<!-- southern-cross-gallery:end -->

## A passion-driven, AI-assisted project

Southern Cross Z80 Studio is an independent retrocomputing project developed with artificial intelligence, guided by an electronics enthusiast with a passion for vintage microprocessor development kits. The human contribution includes defining requirements, choosing features and interfaces, integrating the software, and testing and refining it on real ESP32-S3 hardware. AI assisted with code generation, implementation and troubleshooting. The project combines the original Southern Cross programming experience with modern embedded tools, without claiming authorship of the original computer or its ROMs.

## Designed for Arduino IDE

The ESP32-specific firmware is organised as a conventional Arduino C/C++ sketch, with its supporting source and header files kept alongside it. Open `Firmware/SouthernCross/SouthernCross.ino` directly in Arduino IDE 2.x, install the ESP32 Arduino core (3.3.10 is the reference version) and the required libraries, then select the board and memory settings described in this guide. No separate ESP-IDF project or PlatformIO setup is required. The public package still requires target compilation and hardware validation as described in the validation notes.

## Features
- Hexadecimal keypad, six seven-segment displays, four historical board styles, context-sensitive and general touchscreen menus.
- SCM 1.21, 1.4, 1.5, 1.6, 1.7, 1.8, 1.8-ACIA and SCNEO 1.0 monitor choices; ROM selection and comparison.
- Original SCBUG serial monitor, native commands and guided exercises.
- ASM editor, assembler, disassembler, debugger, software single-stepping, breakpoints, registers, flags and memory.
- Academy, built-in examples, SD explorer and ASM/BIN/HEX import/export where supported.
- LED matrix, relays, DS1216B RTC, DS1213B backup, 6850 ACIA and advanced peripheral models (APU, memory, LCD, RGB, bus, cartridge, CF, EPROM). Some models are experimental, not electrically certified.
- English/French language selection from TFT or web interface, with saved preference.

## Installation
1. Target ES3C28P ESP32-S3 board, 2.8-inch 320 × 240 ILI9341, FT5x06 touch, PSRAM, microSD and ES8311 audio. Verify wiring and flash/PSRAM options for your board.
2. Install Arduino IDE 2.x, Arduino ESP32 core 3.3.10 (reference) and LovyanGFX. Select ESP32S3 Dev Module or the exact board definition. Enable the correct PSRAM type and choose a partition with sufficient application space. See the HTML guide.
3. Open `Firmware/SouthernCross/SouthernCross.ino`, compile and upload. Follow touchscreen calibration if prompted.
4. Copy `SD_CARD/SouthernCross` to the root of a FAT32 microSD card. Alternatively run `python tools/install_sd.py E:/` with your own drive letter. Existing files are preserved unless `--overwrite` is supplied. A clean SD card is recommended.
5. Optional Wi-Fi: run `python tools/prepare_wifi.py`, then edit `Firmware/SouthernCross/WifiPrivate.h` locally with your SSID and password. This file is ignored by Git. Recompile and read the IP from settings/diagnostics or the USB serial monitor. The local web interface has no authentication; use a trusted LAN only, never Internet port forwarding.

## Operation
- Home: select a board style and ROM. Keypad and displays operate on both interfaces.
- Programming: choose an example or open an ASM file, edit, assemble and select Run or Debug. Assembly loads RAM. STOP, Step and Step over control execution; return to entry does not reassemble.
- Terminal: open the original serial monitor, use H for help or the guided command exercises. The keyboard can be hidden.
- Extensions: select a profile and peripheral; explicitly load the demonstration, then run or debug. Loading may replace RAM contents.
- Academy: choose and start a lesson; leaving may restore RAM and restart the monitor.
- SD: browse folders, open ASM, load BIN/HEX or save; respect the active profile RAM address range.

## Layout
`Firmware/SouthernCross/`: sketch and sources; `Firmware/examples/`: examples; `SD_CARD/`: SD payload; `tools/`: installation and EPROM; `Firmware/tests/`: host tests; `LICENSES/`: licence notices.

## Historical heritage, attribution and licensing

The original Southern Cross Z80 was developed by Craig RS Jones for Kitsrus in 1992–1993, building on the TEC-1 designed by John Hardy and Ken Stone in 1983. The Southern Cross was presented by Peter Crowcroft and Craig Jones in Silicon Chip (August 1993); a follow-up article in December 1993 described the LED matrix and relay expansions. This independent ESP32-S3 project aims to preserve that computing heritage and make it accessible for education. It is not an official product or an endorsement by the original authors.

Historical reference: [Craig Jones’s original repository](https://github.com/crsjones/Southern-Cross-Computer-z80), [August 1993 article](https://www.siliconchip.com.au/Issue/1993/August/The%2BSouthern%2BCross%2BComputer) and [Silicon Chip project index](https://www.siliconchip.com.au/Static/SC%20Projects). The historical ROM names and PCB revision identifiers are retained for attribution and compatibility.

The original repository declares the MIT licence (Copyright (c) 2021 Craig RS Jones). For materials actually covered by that licence, use, copying, modification and redistribution are permitted provided the copyright and permission notices are retained in all copies or substantial portions. The full original notice is included in `LICENSES/SouthernCross-MIT.txt` and in the SD ROM tree. The same conditions apply when distributing firmware containing those ROMs.

The monitor ROMs are included in this package; no separate download is required for the supplied monitor choices. The upstream MIT licence does not automatically cover every third-party contribution, alternative ROM or resource obtained elsewhere. Any resource whose provenance or permission is uncertain must be checked with its rights holder before public redistribution.

Historical facts and independently created functional representations are distinguished from third-party photographs, original magazine illustrations, scanned articles and videos. Those materials have separate rights; this project does not claim ownership or permission to redistribute them. Unverified photographs are omitted and replaced by neutral visuals. Historical references are provided as links rather than reproducing the magazine articles.

The original licences for the Z80 core and other components remain separate. The licence for the project-specific ESP32 code has not yet been confirmed by its rights holder; the upstream MIT licence does not automatically grant rights to that code. See `THIRD_PARTY_NOTICES.md` and `LICENSES/` before publishing or redistributing this package.
