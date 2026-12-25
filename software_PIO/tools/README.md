# ESP32⚡openTENS

## Board

- [ESP32-C3 SuperMini](https://www.espboards.dev/esp32/esp32-c3-super-mini/) or [WeMos LOLIN32 Lite](https://www.espboards.dev/esp32/lolin32-lite/)

- openTENS (交流脉冲版电刺激模块_v2)

## Feature

- [DG-Lab coyote pulse format](https://forum.dg-bbs.com/d/18-344-xin-ban-bo-xing-shu-ju-ge-shi-jie-xi) import

- Control panel over WiFi

- WiFi config in data image

- Independent A/B output, intensity adjustment, random playback and channel mirroring

Random playback selects `.pulse` files from LittleFS. Imported waveform content
must not contain whitespace and is limited to 6144 bytes.

## Plan

- Dual channels with electrical isolation

# STM32⚡openTENS

## Board

- [BluePill F103C6](https://mischianti.org/stm32f103c6t6-high-resolution-pinout-and-specs/)

- openTENS (交流脉冲版电刺激模块_v2)

## Feature

- [DG-Lab coyote pulse format](https://forum.dg-bbs.com/d/18-344-xin-ban-bo-xing-shu-ju-ge-shi-jie-xi) prebuilt

- 3x3 matrix keypad with a nonblocking state machine; no protothreads

- Independent A/B intensity adjustment; channel B outputs only when mirrored from A

## Matrix keypad

Rows R1/R2/R3 connect to PA3/PA4/PA5. Columns C1/C2/C3 connect to PA2/PA1/PA0.
Columns are open-drain outputs, initially high; rows are pull-up inputs.
PA15/PB3/PB4/PB5 are freed from keypad use. SPI Flash support is not yet implemented.
SWD remains available.

Key IDs use row-major order:

| Row / column | C1 (PA2) | C2 (PA1) | C3 (PA0) |
| --- | --- | --- | --- |
| R1 (PA3) | 1 | 2 | 3 |
| R2 (PA4) | 4 | 5 | 6 |
| R3 (PA5) | 7 | 8 | 9 |

| Key ID | Action |
| --- | --- |
| 1 / 4 | Increase / decrease A intensity |
| 2 / 5 | Increase / decrease B intensity |
| 3 | Toggle mirroring from A to B, preserving A's running state |
| 6 | Toggle random playback, preserving the running/stopped state |
| 7 | Start when stopped; previous waveform in normal mode or another random waveform when running |
| 8 | Start when stopped; next waveform in normal mode or another random waveform when running |
| 9 | Stop A and its mirrored B output |

Keys 7/8 start the selected waveform when stopped, or select a random waveform
if random mode is enabled. When running in normal mode, they immediately play
the previous/next built-in waveform, wrapping at either end of the list. In
random mode, both keys select and start another random waveform. Neither key
changes random mode.
Toggling random while running restarts output in the new mode; disabling random
uses the last selected built-in waveform. Random selection can repeat the same
waveform. Intensity ranges from 0 to 100 and changes by one per key press.

The scanner waits 1 ms after selecting a column and debounces press and release
for 25 ms. Holding a key produces one event until release. It processes the
first detected key; simultaneous keys are not explicitly rejected.

STM32 uses generated built-in waveforms and has no UART passthrough interface.
`ble.html` is retained as an archived tool.

# SDK

It tries to drive openTENS to work like DG-Lab coyote output pulse [shape and timing](https://www.reddit.com/r/estim/comments/1d0dw1i/dg_lab_coyote_30_review_by_an_electronics/).
So some logics are re-designed and different from sdk_arduino.

## L-boost

| item | as-is | to-be |
| ---- | ----- | ----- |
| duty | fixed 75% | 2%~70% |
| timing | in the beginning of unit | during entire section & unit |
| level | PWM count | PWM duty |

## H-bridge

| item | as-is | to-be |
| ---- | ----- | ----- |
| positive width | fixed 70us | 0~150us |
| gap width | fixed 1ms | fixed 350us |
| negative width | fixed 70us | 0~150us |
| gap width | fixed 1ms | padding to fixed 1ms period |

## Coding

| item | as-is | to-be |
| ---- | ----- | ----- |
| phase switch | loop | timer interrupt |
| user interface | no | web (ESP32) or key (STM32) |

## Platform entry points

- ESP32 Arduino: `setup()` and `loop()` in `src/esp32_arduino.cpp`.
- ESP32 IDF: `app_main()` in `src/esp32_idf.cpp`, with GPIO, timer and mutex initialization inline.
- STM32 Arduino: `setup()` and `loop()` in `src/stm32_shared.cpp`.
- STM32 CMSIS, LibOpenCM3 and ChibiOS: `main()` in `src/stm32_shared.cpp`.
- STM32 Cube LL: `main()` and `MX_GPIO_Init()` in `src/stm32_cube_ll.cpp`.

STM32 platforms use `setupSTM32()` and `loopSTM32()` from `src/stm32_shared.cpp`.
Timer callbacks remain in `src/main.cpp`; shared declarations are in
`include/channel.hpp`. `parseWaveform()` has one implementation in
`include/dg_lab.hpp`, shared by ESP32 and the TinyCC waveform generator.

## ChibiOS driver sources

The manifest includes current PAL/PWM/GPT drivers and optional drivers for SPI,
internal Flash, ADC, I2C, ICU, RTC, CAN, watchdog, UART, USB/serial USB and SPI memory cards.
Unused drivers stay disabled through `HAL_USE_*` and `STM32_*_USE_*` settings;
including source files does not enable those peripherals. Serial, SPI and ADC are disabled. ADC uses the STM32F1-specific low-level driver;
enable `HAL_USE_ADC` and `STM32_ADC_USE_ADC1` to use ADC1.
To enable another driver, configure its HAL/peripheral options and GPIO pins.
Serial NOR and the local Winbond W25Q128JV adapter sources are retained but
excluded from compilation in the manifest.

# Tools

## littlefs-python.py

Arduino default https://github.com/earlephilhower/mklittlefs does not support filename using UTF-8, so https://pypi.org/project/littlefs-python/ is used instead.

Need to install with
```
pip install littlefs-python
```
first. And then set extra_scripts to this py in platformio.ini.

## stm32_waveform.c

To reduce Flash usage in STM32, pre-defined struct is defined and built.

Need to download https://download.savannah.gnu.org/releases/tinycc/ and run in tools directory:
```
..\..\..\Tools\TinyCC\tcc.exe -std=c11 -run stm32_waveform.c ..\data "" > ..\include\stm32_waveform.hpp
```

Generated STM32 presets store UTF-8 filename stems in `WAVEFORM_NAMES` and
original file sizes in bytes in `WAVEFORM_SIZES` (`uint16_t`). Both arrays follow
`WAVEFORM_LISTS` order. Names retain the full stem and omit `.pulse`; files
larger than 65535 bytes are rejected. `Waveform_t` contains only waveform data.
## STM32CubeMX\openTENS.ioc

STM32CubeMX is used to simplify code for STM32Cube LL driver.

Need to download https://www.st.com/en/development-tools/stm32cubemx.html, and then generate code.

Finally copy functions called SystemClock_Config/MX_TIM2_Init/MX_TIM3_Init/MX_GPIO_Init from STM32CubeMX\Core\Src\main.c to src\stm32_cube_ll.cpp.
