<div align="center">

[![Staplez Studio Banner](https://github.com/staplez-studio/BluePill_Extra_Applications/raw/main/github-banner-1024x512.png?raw=true)](https://github.com/staplez-studio/BluePill_Extra_Applications)

# PJ26 Dual Flasher: Serial Adapter + USBi
### One firmware image, two tools, switched with the SW2 button · DX-SMART PJ26

**Turn a spare DX-SMART PJ26 (STM32F103C8T6) into a USB-serial adapter for flashing an ESP32-CAM, and into an Analog Devices USBi for programming the audio board's SigmaDSP from SigmaStudio, in a single flash.**

![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-03234B)
![Board](https://img.shields.io/badge/board-DX--SMART%20PJ26-informational)
![USB](https://img.shields.io/badge/USB-native%20CDC--ACM%20%2B%20USBi-brightgreen)
![Image](https://img.shields.io/badge/flash%20image-46.8%20KB-lightgrey)
![Licence](https://img.shields.io/badge/licence-free%20for%20personal%20use-yellowgreen)
![Hardware tested](https://img.shields.io/badge/hardware%20tested-combined%20image%20not%20yet-orange)

[Which flasher](#which-flasher-for-which-board) · [How it works](#how-it-works) · [SW2 button](#sw2-button) · [Screens](#screens) · [Pins](#pins-in-each-mode) · [Flashing](#flashing) · [Building](#building) · [OS](#staplez-studio-os-integration) · [Credits](#credits-and-licence)

**By [Staplez Studio](https://github.com/staplez-studio)** · Repository: [github.com/staplez-studio](https://github.com/staplez-studio) · Licence: [LICENSE.md](LICENSE.md)

</div>

---

One `.hex` file puts **two firmwares** on a PJ26 board. **Hold the SW2 button for about 2 seconds** (a progress bar shows on the OLED) and the board restarts as the other one. A quick **tap** flips the screen between the pin guide and the detailed status page. The last mode is remembered when you unplug it.

| Mode | What the PC sees | What it does |
|---|---|---|
| **Serial adapter** (default) | A USB serial (COM) port | 3.3 V USB-to-serial adapter with ESP32 auto-reset, for flashing an ESP32-CAM and general serial work. Details: [docs/SERIAL_ADAPTER.md](docs/SERIAL_ADAPTER.md) |
| **USBi** | *Analog Devices USBi* (0456:7031) | Lets SigmaStudio program a SigmaDSP (ADAU1701/1401) over I2C or SPI. Details: [docs/usbi/](docs/usbi/) and the [USBi_BluePill](https://github.com/staplez-studio/USBi_BluePill) repository |

> **Honest status:** the serial adapter on its own was confirmed on a real PJ26 (the firmware starts, the OLED works, the PC detects the USB device). This combined image, the mode switch and the new screens are built and checked on a PC only, not yet run on a board. The first run on hardware is the real test. Please report what you see.

## Which flasher for which board
Use each flasher for its intended job, and do not flash a board with the wrong one.

| Board you want to program | Use this mode | Why |
|---|---|---|
| **ESP32-CAM** | **Serial adapter** (the PC sees a COM port) | Flashes the cam's firmware with the Arduino IDE or `esptool`. |
| **Audio board** (SigmaDSP ADAU1401 / 1701) | **USBi** (the PC sees an *Analog Devices USBi*) | SigmaStudio writes the DSP program over I2C or SPI. |

Plug in only the board you are flashing, and **unplug the cam or audio board again when you are done**. Neither should stay connected while the other flasher is running.

The OS is a separate project. When the board runs Staplez Studio OS, the cam is wired to its own pins; see [Staplez Studio OS integration](#staplez-studio-os-integration).

## How it works
```text
Reset / power-up
      |
      v
 launcher (0x08000000) -- reads the saved mode -- pulls USB D+ low 150 ms (PC sees an unplug) -- jumps to:
      |                                                          |
      v                                                          v
 serial adapter (0x08001000)                              USBi (0x08005000)
 hold SW2 ~1.8 s -> save "USBi" and reset            hold SW2 ~1.8 s -> save "serial adapter" and reset
```
- **Launcher** (632 bytes): chooses the mode and forces the USB re-connect. The board has a fixed 1.5 kOhm pull-up on D+, so without the 150 ms pulse the PC would never notice the change.
- **One mode at a time.** After a switch the chip restarts, so every pin goes back to its power-up state before the other firmware sets up its own.
- **Saved mode:** one 1 KB flash page (`0x0800FC00`) holds the last mode. If nothing is saved yet, the board starts as the **serial adapter**. A full chip erase forgets the saved mode.
- **If a mode will not start** (damaged or missing), the launcher falls back to the other one.

| Flash address | Size used | Contents |
|---|---|---|
| `0x08000000` | 632 B of 4 KB | Launcher |
| `0x08001000` | 14.5 KB of 16 KB | Serial adapter (includes the screens) |
| `0x08005000` | 26.3 KB of 43 KB | USBi (includes the screens) |
| `0x0800FC00` | 1 KB | Saved mode |
| `0x08010000` | up to 64 KB | Staplez Studio OS (optional; see the OS section) |

## SW2 button
SW2 is on **PB12** and is already on the board; nothing to wire. SW1 is the reset button and is not used for switching. The firmware works out whether the button pulls the pin low or high, so it copes with either wiring. After a switch the new firmware is told the polarity by the old one (through a backup register), so you can keep holding SW2 until the restart without it being mistaken for a new press: it waits until you let go once. **After a plain power-up or reset, do not hold SW2** (the idle level is read at that moment).

SW2 is the only control, and it does three things:

| What you do | What happens |
|---|---|
| **Tap** (under 0.4 s) | Flips between the **pin guide** and the detailed **status page**. Also skips the boot screen and dismisses the "all done" screen. |
| **Hold** (over 0.4 s) | The **SWITCHING** screen appears with a progress bar. Keep holding to about 1.8 s and the board restarts as the other firmware. Let go early and it cancels. |
| **During a flash** | Ignored on purpose, so a bump cannot interrupt a flash or download. |

## Screens
Both firmwares share one screen flow, drawn landscape at 128x64, the same direction as the Staplez Studio OS:

| Screen | When | What it shows |
|---|---|---|
| **Boot** | First 1.6 s after power-up or a switch | `STARTING SERIAL FLASHER` or `STARTING FLASHER EMULATOR`, the computer-board-target animation and `LOADING...`. It then goes straight into the last mode with no choice to make |
| **Pin guide** | Resting screen | The pin guide. The USB state sits at the top right (`WAITING`, `CONNECT`, `READY`, then `PORT OPEN` on the adapter or `ACTIVE` on USBi), and two hints sit at the bottom in both modes: `TAP SW2: INFO` and `HOLD SW2: SWITCH EMULATOR` |
| **Status page** | Tap SW2 | The detailed text page (adapter: USB state, baud, DTR/RTS, byte counters. USBi: bus, last write/read, counters) |
| **Flashing** | A flash or download is running | `FLASHING / DO NOT UNPLUG`, data packets going from a small computer through the board to the target, and a live `SENT 000 KB` counter (switches to MB above 999 KB) |
| **All done** | About 2 s after the data stops | `ALL DONE! DISCONNECT DEVICE`, then back to the pin guide after about 20 s or a tap |
| **Switching** | Hold SW2 | Button picture, progress bar and percentage, then `RESTARTING` |
| **Dim** | 3 minutes with nothing happening | Brightness drops to protect the OLED; any activity or SW2 wakes it |

How a flash is noticed: it counts the bytes the PC sends towards the target (adapter: PC to CAM bytes, USBi: bytes written to the DSP). A burst of 2 KB within 4 s (adapter) or 1 KB within 4 s (USBi) starts the flashing screen; 2.5 s (adapter) or 2 s (USBi) without data ends it. Typing in a serial monitor or dragging a SigmaStudio slider is far too slow to trigger it. The counter shows data sent, not a percentage, because the firmware cannot know the file size. The thresholds are `SCR_FLASH_MIN` and `SCR_IDLE_DONE_MS` at the top of `common/screens.h`.

If no OLED is fitted, SW2 still switches firmware (hold about 1.8 s); there is just nothing to look at.

## Pins in each mode
Only one mode runs at a time, but the headers are shared, so what you wire to them matters.

| Pin | Serial adapter | USBi |
|---|---|---|
| PA11 / PA12 | USB D- / D+ (breakout board, plus 1.5 kOhm PA12 to 3V3) | Same, same wiring |
| PA0 / PA1 | not used | I2C SCL / SDA to the DSP |
| PA2 / PA3 | UART TX / RX to the target | PA2: debug log (log builds only). PA3: target reset (open-drain) |
| PA4 / PA5 | not used (level-meter input in the OS) | SPI chip-select 1 / SPI clock |
| PB13 / PB15 | GPIO0 / EN of the ESP32 (open-drain) | not used |
| PA6 / PA7 | not used | SPI MISO / MOSI |
| PB0 / PB1 | not used | SPI chip-select 2 / 3 |
| PB10 | not used | SPI chip-select 4 |
| PB11 | Blue LED (data activity) | Blue LED (heartbeat) |
| PB12 | SW2 button | SW2 button |
| PB8 / PB9 | OLED SCL / SDA (1.3" 0x3C) | OLED SCL / SDA (same wiring, same as the Staplez Studio OS) |
| PC13 / PC14 / PC15 | not used | SPI chip-select 5, AUX1, AUX2 |

**Things to know**
- The cam is connected only while you flash it, and the audio board only while you flash it, so the shared pins never meet two devices at once. Use each flasher for its own board.
- One OLED on PB8/PB9 serves the OS, the serial adapter and USBi.
- Both firmwares use the same USB breakout board on PA11/PA12 and the same 1.5 kOhm resistor, so nothing is re-wired when you switch.

## Flashing
Use the PJ26's **own USB-C** (the CH340). The USB breakout cable on PA11/PA12 must be **unplugged** while you flash.

1. Plug in only the board's own USB-C cable.
2. Start **MCUISP** and select the PJ26 in the port box. Speed **115200**.
3. Open `prebuilt/pj26_dual.hex`.
4. Choose the DTR/RTS auto-entry option **`Reset@DTR High(>+3V), ISP@RTS Low`**. If it will not connect, try `Reset@DTR Low(<-3V), ISP@RTS Low`. (Both are the settings from the PJ26 guides used in the USBi project.)
5. Tick **Verify**. Leave option bytes and read-protection alone.
6. Click **Start ISP**. While the log says waiting, press the board's **reset button**.
7. Watch for erase, 100% programming and verify OK. The `RDP did not enable` warning is harmless.
8. When it finishes, unplug and replug the USB-C. The board starts as the **serial adapter** (OLED boot screen `UART ADAPTER`, then the pin guide).
9. Plug the USB breakout cable into the PC. Hold **SW2** for about 2 seconds to swap to USBi, hold it again to swap back.

Flash the whole file every time. It contains all three parts. The saved-mode page is not in the file, so your last mode survives a re-flash.

`pj26_dual.hex`: 114272 bytes, SHA-256 `398eca2bfcf9a07dce03db112554ae17a1eb0ff907745f5cc252ad89ecec9cdf` (launcher + serial adapter + USBi, no OS)

## Building
Needs `clang`, `ld.lld`, `llvm-objcopy` (LLVM) and Python 3. No ST or Arm toolchain is required.
```sh
./build.sh          # builds all three parts and writes prebuilt/pj26_dual.hex and .bin
```
```text
launcher/   launcher.c, link.ld         the 632-byte boot stage
adapter/    serial adapter source       linked at 0x08001000, vector table moved there
usbi/       USBi source (ST HAL)        linked at 0x08005000, built without libc (common/rt.c supplies memcpy/memset)
common/     modeswitch.h, rt.c          button, flash page save and restart; tiny C runtime
common/     portrait.h, screens.h, pg_font.h, font5x7.h   the shared screens (drawing, flow, fonts)
tools/art/  portrait2/3.py, anim2.py, gen_data.py    the pixel-art scripts that made the screens and their data headers
tools/      merge.py                    joins and checks the three parts
prebuilt/   pj26_dual.hex/.bin
docs/       SERIAL_ADAPTER.md, usbi/    the full documents of the two firmwares
```
`merge.py` stops the build if a part is too big for its region, if a part's vector table is not 512-byte aligned, or if a stack or reset vector is out of range.

## What changed in the two firmwares
- **Serial adapter:** now linked at `0x08001000`, moves its vector table there, reads SW2 and can switch. The old text screen is kept as the status page. The OLED bit-bang I2C runs faster once the 72 MHz clock is up, so animations stay smooth.
- **USBi:** now linked at `0x08005000` (vector table offset `0x5000`), reads SW2 and can switch. The old text screen is kept as the status page. The stats now also count bytes written to the DSP. It builds with clang and a few lines of C runtime instead of arm-none-eabi-gcc. One header include in the CMSIS package was changed so clang uses the GNU inline-assembly header.
- The USBi build in this repository is the clean one (no debug log). The log builds exist in the USBi repository.

## Not yet proven on hardware
- The switch itself: flash page erase and write, restart, and the PC noticing the new USB device.
- The new screens on a real OLED: the picture is pixel-checked against the approved previews on a PC, but the I2C speed, the flash detection thresholds and the timing of the animation have not been tried with a real flash. `OLED_DLY_FAST` in `adapter/oled.c` sets the adapter's I2C speed (lower the number if the screen shows noise; raise it for a slower bus).
- The SW2 polarity detection on your board. If a press does nothing, tell me the voltage on PB12 with SW2 up and down.
- Everything listed as unproven in the two original documents.

## Credits and licence
Copyright (c) 2026 **Staplez Studio**. Free for personal, non-commercial use with credit and a link to the original repository; commercial use needs a licence from Staplez Studio. Full terms in [LICENSE.md](LICENSE.md). Commercial licensing: StaplezStudio@gmail.com.

Original work by Staplez Studio: the USBi firmware ([USBi_BluePill](https://github.com/staplez-studio/USBi_BluePill)), the serial adapter, this launcher and mode switch, and the artwork.

| Component | Author | Licence | Where |
|---|---|---|---|
| STM32Cube HAL, CMSIS device headers, USB device library | STMicroelectronics ([STM32CubeF1](https://github.com/STMicroelectronics/STM32CubeF1)) | BSD-3-Clause | `usbi/Drivers`, `usbi/Middlewares` (texts in `usbi/licenses`) |
| CMSIS-Core | Arm | Apache-2.0 | `usbi/Drivers/CMSIS` |
| Spleen 5x8 bitmap font | Frederic Cambus ([fcambus/spleen](https://github.com/fcambus/spleen)) | BSD-2-Clause | `usbi/USBi/font5x8.h` |
| USB, CDC, SH1106 and ESP32 auto-reset references | USB-IF, Solomon Systech, Espressif | specifications, followed and re-written | adapter |
| USB ID 1209:0001 (adapter mode) | pid.codes | test pair, personal use only | adapter |
| USB ID 0456:7031 (USBi mode) | Analog Devices | used for SigmaStudio compatibility, personal use only | USBi |
| LLVM Project | clang, lld | not distributed | build |
| DX-SMART | The PJ26 board and its guides | reference | board |

The adapter's 5x7 font table (`adapter/font5x7.h`) was supplied with the project: Staplez Studio to confirm its origin.

*Analog Devices, USBi, SigmaDSP, SigmaStudio, STM32, STMicroelectronics, WCH and CH340 are trademarks of their owners. This project is independent and is not affiliated with or endorsed by any of them.*

## Staplez Studio OS integration
Staplez Studio OS is its own project; this image only adds a launcher so the OS and the two flashers share one chip. Flash map: launcher 0x08000000, serial adapter 0x08001000, USBi 0x08005000, mode page 0x0800FC00, OS 0x08010000 (64 KB, boots by default).
Build the OS in CubeIDE (linked at 0x08010000), then merge: `OS_BIN=path/to/os.bin ./build.sh` produces `pj26_all.hex`.
In the OS, the **Flasher** app has two pages (serial / USBi) switched with the IR remote left/right; BACK returns to the menu, START restarts into the chosen flasher. With the OS installed the choice is one-shot: a reset or replug returns to the OS. Hold SW2 inside a flasher to switch to the other one.
Not yet tested on hardware: OLED fast I2C timing, flash-detection thresholds, launcher one-shot, PB8/PB9 sharing.
