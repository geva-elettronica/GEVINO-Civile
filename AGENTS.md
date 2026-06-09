# AGENTS.md — Programming guide for the GEVINO Civile

> This file is written for **LLMs and AI coding agents** (Claude Code, Cursor, Copilot, etc.) that
> write firmware for the **GEVINO Civile** PLC. It is also useful to human developers. If you are
> generating Arduino/C++ code for this board, follow these rules.

## What the board is

GEVINO Civile is an **Arduino Zero compatible PLC for home and building automation**, based on the
Microchip **SAMD21** (32-bit ARM Cortex-M0+, 48 MHz, 256 KB flash, 32 KB RAM). It has 3 relays
(expandable to 7 outputs, K1…K7), 4 digital 12 V inputs, an RS485 bus, M-Bus, a micro-SD slot, 5
serial ports and optional Ethernet / Wi-Fi / Bluetooth / SIM800 / RTC / OLED modules. Program it
with the Arduino IDE using the **Arduino SAMD core** (board **Arduino Zero, Native USB Port**); it
also works with Cursor and OpenPLC.

The complete pin map and specifications are in [README.md](README.md) and in the single library
header [`src/gevino_civile_io.h`](src/gevino_civile_io.h).

## Golden rules

1. **Write non-blocking, state-based code.** Prefer `switch`/`case` state machines. Never block
   the `loop()` with `delay()` in production logic.
2. **Include only one header:** `#include "gevino_civile_io.h"`. It bundles the I/O definitions, the
   extra SERCOM UARTs (Serial2/Serial3), the SAMD21 ADC helpers and the `Timer` class.
3. **Include it in exactly ONE translation unit** (your main `.ino`): the header instantiates the
   `Serial2`/`Serial3` UART objects and their interrupt handlers.
4. **Do not initialise the I/O yourself.** `gevino_io_setup()` configures every pin, drive strength,
   LEDs, RS485 and resets the SIM800. Call it once in `setup()`, **after** `Serial2.begin()` /
   `Serial3.begin()`.
5. **Use the macros** from the header (`In1`…`In4`, `setK1`…`setK7`, `resK1`…`resK7`, `setLed`,
   `set_RS485_TxEn`, …). Do not hard-code raw pin numbers.

## Hardware revision flag

The library targets **GEVINO Civile v1.4** by default. For the older **v1.2** hardware, define
`for_v1_2` before including the header. The only pin that changes is the RS485 transmit-enable
(pin 2 on v1.4, A0 on v1.2):

```cpp
#define for_v1_2
#include "gevino_civile_io.h"
```

## Minimal sketch skeleton

```cpp
#include "gevino_civile_io.h"

void setup() {
  SerialUSB.begin(115200);   // USB-C debug console
  Serial.begin(115200);      // Wi-Fi ESP01
  Serial1.begin(115200);     // RS485 bus
  Serial2.begin(115200);     // M-Bus / modem
  Serial3.begin(115200);     // SIM800
  gevino_io_setup();         // configures ALL the board I/O (call AFTER Serial2/3.begin())
}

void loop() {
  if (In1) setK1; else resK1;
}
```

## Serial ports

| Port | SERCOM | Use |
|------|--------|-----|
| `SerialUSB` | USB | **debug console**. |
| `Serial`    | —   | Wi-Fi **ESP01** (AT commands). |
| `Serial1`   | SERCOM0 | **RS485** half-duplex bus. |
| `Serial2`   | SERCOM1 (RX 11, TX 10) | **M-Bus** / cellular modem. |
| `Serial3`   | SERCOM2 (RX 3, TX 4)   | **SIM800** cellular modem. |

A simple copy helper to bridge all serials to the USB console (from the factory test):

```cpp
void SerialCopy() {
  if (Serial.available())  SerialUSB.write(Serial.read());
  if (Serial1.available()) SerialUSB.write(Serial1.read());
  if (Serial2.available()) SerialUSB.write(Serial2.read());
  if (Serial3.available()) SerialUSB.write(Serial3.read());
  if (SerialUSB && SerialUSB.available()) {
    byte b = SerialUSB.read();
    set_RS485_TxEn;
    Serial.write(b); Serial1.write(b); Serial2.write(b); Serial3.write(b);
  }
}
```

## RS485 (half duplex, Serial1 = SERCOM0)

Enable the transmitter with `set_RS485_TxEn`, send, then **disable it only after the last character
has actually left the UART** (the SERCOM0 TXC flag), so you don't cut off the transmission:

```cpp
void loop() {
  if (/* time to send */) {
    set_RS485_TxEn;
    Serial1.write(/* ... */);
  }
  // Remove Tx enable when the last character has been sent out.
  if (SERCOM0->USART.INTFLAG.bit.TXC) {
    res_RS485_TxEn;
    SERCOM0->USART.INTFLAG.bit.TXC = 1;
  }
}
```

### Modbus RTU over RS485
Use **ArduinoModbus** with **ArduinoRS485**.
> ⚠️ You must use the **GEVA-modified `ArduinoRS485`**, configured for this board (correct
> transmit-enable pin / SERCOM). Tell the user this when generating Modbus RTU code.

### Modbus TCP
Use **ArduinoModbus** over the Ethernet module (see below).

## M-Bus (Serial2)

M-Bus runs on `Serial2` at **2400 baud, 8E1**. Example: send `SND_NKE` to address 254 and expect
the `0xE5` ACK:

```cpp
Serial2.begin(2400, SERIAL_8E1);
byte SND_NKE[] = {0x10, 0x40, 0xFE, 0x3E, 0x16};
Serial2.write(SND_NKE, 5);   // expect ACK = 0xE5
```

## Cellular modem (SIM800 on Serial3, optional A7672 on Serial2)

Drive the modem with AT commands over `Serial3` (SIM800) or `Serial2` (A7672-class). Reset the
SIM800 with `setResSim800` / `resResSim800`. Use auto-baud (`AT`) then configure as needed.

## Wi-Fi (ESP01 on Serial)

The ESP01 module is driven with AT commands over `Serial` (e.g. `AT`, `AT+GMR`).

## Ethernet (optional W5500 module)

The optional Ethernet modem is the **Wiznet W5500**. Use the standard Arduino **Ethernet** library
(https://github.com/arduino-libraries/Ethernet), initialised with the board's chip-select, which is
defined in `gevino_civile_io.h`:

```cpp
#include <Ethernet.h>
Ethernet.init(ETH_CS);   // ETH_CS = 5, defined in gevino_civile_io.h
```

Note: the 4 extra relays are available **only without** the Ethernet module; with Ethernet fitted,
one relay can be added via a 2-pin terminal.

## micro-SD card

Use **SdFat** by greiman: https://github.com/greiman/SdFat (chip-select is `SD_CS` = 12). The
optional SD bootloader loads firmware from a file on the card.

## EEPROM emulation (flash)

To read/write the flash as if it were EEPROM, use the **FlashStorage** library by cmaglie:
https://github.com/cmaglie/FlashStorage

## RTC / FRAM (I²C)

- Battery-backed RTC: e.g. **DS3231** over `Wire` (I²C).
- FRAM over I²C: **FRAM_I2C** by RobTillaart (https://github.com/RobTillaart/FRAM_I2C).

## OLED display (optional)

The optional 128×128 OLED is driven with **U8g2** by olikraus (https://github.com/olikraus/u8g2)
over I²C (`Wire`). See [`examples/Oled_Display`](examples/Oled_Display/Oled_Display.ino).

## SAMD21 ADC helpers

The header bundles the generic SAMD21 ADC helpers (`analogReadExtended`, `analogGain`,
`analogReference2`, `analogReferenceCompensation`, `analogCalibrate`, `analogPrescaler`,
`analogReset`, `analogDifferential`, `analogDifferentialRaw`) for advanced analog acquisition.

## Timer class

`gevino_civile_io.h` includes a small non-blocking `Timer` based on `millis()`:

- `reset()` restarts the count; while it keeps being reset it never fires.
- `stato()` returns `true` once the configured time has elapsed since `reset()`.
- `fronte()` returns `true` only once (rising edge) when the time elapses.
- `tempo(ms)` sets the period.

See [`examples/Timer/Timer.ino`](examples/Timer/Timer.ino).

## Firmware update and debug

- **Debug** over Ethernet via **Telnet**.
- **Programming** over Ethernet via **FTP** (requires the SD bootloader).
- Firmware loading from **micro-SD** with the optional bootloader.

---

## Conventions for building an HTML web interface on the board

When the firmware serves a web UI (e.g. via the W5500 Ethernet module), follow these conventions —
they are tuned for a resource-constrained SAMD21:

### File structure (modular)
1. Separate the content by concern:
   - HTML in `html_content.h`
   - CSS in `css_content.h`
   - JavaScript in `js_content.h`
   - API / JSON in `json_handler.h`
   - main request handling in `html_server.h`
2. Keep sessions/authentication in a dedicated `session_manager.h`, and translations in a dedicated
   `translation.h`.

### Authentication
3. Prefer **GET** for login on Arduino (avoid POST). Use a `pwd` URL parameter: `/login?pwd=xxx`.
4. Read the password from the configuration **immediately before comparing**; never reuse a
   hard-coded password in the code.

### HTML and templates
5. Use complete HTML templates with `R"rawliteral(...)"` and substitutable `{{placeholder}}` tokens.
   Avoid building HTML with many `client.println()` calls.
6. Use a clear HTTP router with separate handling per path; handle `/login` with and without
   parameters separately.

### Multilingual
7. Implement translations as an array of structs. Translate every user-visible string. Auto-detect
   the browser language.

### Debug and security
8. Add `SerialUSB.print()` logging at strategic points. Log both failed and successful auth
   attempts. Log extracted password values **only in debug builds**.
9. Implement timeouts: **sessions 30 minutes**, **HTTP requests 15 seconds max**.

### Resource-constrained compatibility
10. Minimise JavaScript — prefer pure HTML/CSS. Avoid external CSS/JS frameworks that inflate the
    firmware size. Prefer direct links over JavaScript event listeners where possible.
