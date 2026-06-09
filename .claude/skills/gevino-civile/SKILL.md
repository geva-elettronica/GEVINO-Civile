---
name: gevino-civile
description: Use when writing Arduino/C++ firmware for the GEVA GEVINO Civile home/building-automation PLC (SAMD21, Arduino Zero compatible). Covers the single-header library, relay/input macros (K1-K7, In1-In4), the 5 serial ports, RS485 + Modbus, M-Bus, SIM800/ESP01 modems, Ethernet (W5500), SD (SdFat), flash-as-EEPROM (FlashStorage), RTC/FRAM, the OLED (U8g2), the non-blocking ADC and Timer, the for_v1_2 build flag, and HTML web-UI conventions.
---

# GEVINO Civile firmware

You are writing firmware for the **GEVINO Civile** — an Arduino Zero compatible PLC for home and
building automation, based on the Microchip SAMD21 (ARM Cortex-M0+, 48 MHz, 256 KB flash, 32 KB
RAM), made by GEVA Elettronica. Build in the Arduino IDE / arduino-cli with the **Arduino SAMD
core**, board **Arduino Zero (Native USB Port)**. It also works with Cursor and OpenPLC.

## Read these first
- [`AGENTS.md`](../../../AGENTS.md) — the full programming guide (this skill is its short form).
- [`src/gevino_civile_io.h`](../../../src/gevino_civile_io.h) — the single library header with every
  pin macro and function. When unsure of a name or pin, read this file rather than guessing.

## Non-negotiable rules
1. **Include exactly one header:** `#include "gevino_civile_io.h"`. It bundles I/O, the extra SERCOM
   UARTs (Serial2/Serial3), the SAMD21 ADC helpers and the `Timer` class.
2. **Include it in exactly ONE translation unit** (the main `.ino`): the header instantiates the
   `Serial2`/`Serial3` UART objects and their ISRs.
3. **Call `gevino_io_setup()` once in `setup()`, AFTER `Serial2.begin()` / `Serial3.begin()`**, and
   do **not** initialise pins yourself.
4. **Use the macros**, never raw pin numbers: inputs `In1`…`In4` (`digitalRead`, active = HIGH),
   relays `setK1`…`setK7` / `resK1`…`resK7`, LEDs `setLed`/`resLed`, RS485 `set_RS485_TxEn` /
   `res_RS485_TxEn`, modem `setResSim800` / `resResSim800`.
5. **Write non-blocking, state-based code.** Prefer `switch`/`case` and `millis()` / the bundled
   `Timer`. Do **not** use `delay()` in production `loop()` logic.

## Hardware revision
Default target is v1.4. For the older v1.2 hardware, `#define for_v1_2` before including the header
(the only pin that changes is the RS485 transmit-enable: pin 2 on v1.4, A0 on v1.2).

## Skeleton

```cpp
#include "gevino_civile_io.h"

void setup() {
  SerialUSB.begin(115200);   // USB-C debug
  Serial.begin(115200);      // Wi-Fi ESP01
  Serial1.begin(115200);     // RS485
  Serial2.begin(115200);     // M-Bus / modem
  Serial3.begin(115200);     // SIM800
  gevino_io_setup();         // AFTER Serial2/3.begin()
}

void loop() {
  if (In1) setK1; else resK1;
}
```

## Serial ports
- `SerialUSB` → USB-C **debug console**.
- `Serial` → Wi-Fi **ESP01** (AT commands).
- `Serial1` → **RS485** (SERCOM0). Enable with `set_RS485_TxEn`; only `res_RS485_TxEn` after
  `SERCOM0->USART.INTFLAG.bit.TXC` confirms the last byte was sent.
- `Serial2` → **M-Bus** / modem (SERCOM1, RX 11 / TX 10). M-Bus uses 2400 baud, `SERIAL_8E1`.
- `Serial3` → **SIM800** modem (SERCOM2, RX 3 / TX 4).

## Recipes (see AGENTS.md for full code)
- **Modbus RTU:** ArduinoModbus + **GEVA-modified ArduinoRS485** (warn the user it must be the GEVA
  version). **Modbus TCP:** ArduinoModbus over Ethernet.
- **Ethernet (W5500):** standard `Ethernet` library, `Ethernet.init(ETH_CS)` (`ETH_CS` = 5). The 4
  extra relays are available only without the Ethernet module.
- **SD card:** SdFat by greiman (chip-select `SD_CS` = 12).
- **EEPROM emulation:** FlashStorage by cmaglie.
- **RTC/FRAM:** DS3231 and RobTillaart FRAM_I2C over `Wire` (I²C).
- **OLED:** U8g2 by olikraus over I²C (see the Oled_Display example).
- **ADC:** generic SAMD21 helpers (`analogReadExtended`, `analogGain`, `analogReference2`,
  `analogCalibrate`, `analogPrescaler`, `analogDifferential`, …) are bundled in the header.

## HTML web UI
If you build a web interface, follow the resource-constrained conventions in **AGENTS.md**
(modular `*_content.h` files, GET-based login with a `pwd` param, `R"rawliteral(...)"` templates
with `{{placeholders}}`, struct-array translations, 30-min session / 15-s request timeouts, minimal
JavaScript).
