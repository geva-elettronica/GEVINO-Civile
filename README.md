# GEVINO Civile

![GEVINO Civile](images/GEVINO_Civile.png)

**GEVINO Civile** is an affordable, Arduino-compatible **PLC for home and building automation**,
built around the Microchip **SAMD21** microcontroller (32-bit ARM Cortex-M0+). It is **Arduino Zero
compatible**, so you program it with the standard Arduino IDE / Arduino SAMD core (it also works
with Cursor and OpenPLC), while getting mains-grade relay outputs, 12 V inputs, an RS485 bus, a
micro-SD slot and a rich set of optional radios (Wi-Fi, Bluetooth, cellular modem, M-Bus, Ethernet).

Designed and manufactured by **[GEVA Elettronica](https://www.gevaelettronica.it)** (Italy).

> Looking to program the board? Jump to **[Quick start](#quick-start)**.
> Writing firmware with an AI coding assistant? Read **[AGENTS.md](AGENTS.md)** — the LLM/agent
> programming guide for this board.

---

## Highlights

- **Arduino Zero compatible** — program it with the Arduino IDE / Arduino SAMD core (also Cursor, OpenPLC).
- **3 relays** 250 VAC / 30 VDC, 5 A — expandable to **7 outputs** (K1…K7).
- **4 digital inputs**, 12 V.
- **RS485** bus, plus **M-Bus** support.
- **5 serial ports**: USB, Wi-Fi (ESP), cellular modem (SIM800), RS485, M-Bus.
- **micro-SD** card slot and **micro-USB** programming/debug port.
- **19 status LEDs** (inputs, outputs, serial, power).
- **I²C + SPI** buses available.
- Optional **Ethernet, Wi-Fi, Bluetooth, RTC, cellular modem, M-Bus, internal 220 V PSU, OLED display**.

---

## Technical specifications

### General

| | |
|---|---|
| Type | Home / building-automation PLC, Arduino Zero compatible |
| Power supply | 12 V (optional internal 220 VAC → 12 V power supply) |
| Programming | Arduino IDE, Cursor, OpenPLC |

### Inputs / Outputs

- **3 relays**, 250 VAC / 30 VDC, **5 A**. Standard configuration.
- **Up to 7 outputs** (K1…K7): 4 additional relays are optional, available **only in the absence of
  the Ethernet module**. With the Ethernet module fitted, **1 relay can be added** via a 2-pin terminal.
- **4 digital inputs**, 12 V.

### Buses and connectivity

- **1 RS485** port (half duplex) + **M-Bus**.
- **I²C** and **SPI** buses.
- **5 serial ports**: USB, Wi-Fi (ESP), cellular modem (SIM800), RS485, M-Bus.

### Front panel

- micro-SD card slot
- micro-USB port
- **19 LEDs** for inputs, outputs, serial and power

### Processor

- 32-bit **ARM Cortex-M0+**, 48 MHz (Microchip SAMD21)
- Flash memory **256 KB**, RAM **32 KB**

### Optional modules

- Ethernet RJ45 module (Wiznet **W5500**)
- Wi-Fi **ESP01** module
- Bluetooth **HC-xx** module
- Cellular modem **SIM800**
- **M-Bus**
- Battery-backed **RTC**
- Internal **220 VAC → 12 V** power supply
- **OLED display** 128×128 pixel
- Bootloader for firmware loading from micro-SD

### Update and debug

- **Debug via Ethernet Telnet.**
- **Programming via Ethernet FTP** (requires the SD bootloader).
- Firmware loading from micro-SD (with the optional bootloader).

---

## Hardware revisions

The library targets the current **GEVINO Civile (v1.4)** by default. To build for the older **v1.2**
hardware, define `for_v1_2` before including the header:

```cpp
#define for_v1_2
#include "gevino_civile_io.h"
```

The only pin that changes between revisions is the **RS485 transmit-enable**: pin **2** on v1.4,
**A0** on v1.2.

---

## Pinout / pin mapping

Functions are exposed through named macros defined in
[`src/gevino_civile_io.h`](src/gevino_civile_io.h). Pin numbers refer to the Arduino SAMD
(Arduino Zero) numbering.

### Digital inputs (12 V)

| Macro | Arduino pin |
|-------|-------------|
| `In1` | A1 |
| `In2` | A2 |
| `In3` | A3 |
| `In4` | A4 |

`In1` … `In4` return the pin level via `digitalRead` (active = HIGH).

### Relay outputs

3 relays standard, up to 7 outputs (K5–K7 optional).

| Macro | Arduino pin | Set / Reset |
|-------|-------------|-------------|
| `K1` | 6  | `setK1` / `resK1` |
| `K2` | 7  | `setK2` / `resK2` |
| `K3` | 8  | `setK3` / `resK3` |
| `K4` | 9  | `setK4` / `resK4` |
| `K5` | 42 (PA03) | `setK5` / `resK5` |
| `K6` | 38 (PA13) | `setK6` / `resK6` |
| `K7` | A5 | `setK7` / `resK7` |

### System / bus pins

| Macro | Arduino pin | Function |
|-------|-------------|----------|
| `Rs485_TxEn` | 2 (v1.4) / A0 (v1.2) | RS485 transmit enable (half duplex) — `set_RS485_TxEn` / `res_RS485_TxEn` |
| `ResSim800` | 27 (PA28) | SIM800 modem reset — `setResSim800` / `resResSim800` |
| `SD_CS` | 12 | micro-SD chip-select |
| `ETH_CS` | 5 | W5500 Ethernet chip-select |
| `Mbus_Bt_Tx` | 10 | Serial2 TX (M-Bus / modem) |
| `Mbus_Bt_Rx` | 11 | Serial2 RX (M-Bus / modem) |
| `LedRx_name` | 25 | RX LED — `setLedRx` / `resLedRx` |
| `LedTx_name` | 26 | TX LED — `setLedTx` / `resLedTx` |
| `LED_BUILTIN` | — | yellow front LED — `setLed` / `resLed` |

### Serial ports

| Port | Use |
|------|-----|
| `SerialUSB` | USB-C native port — **debug / programming console** |
| `Serial`    | Wi-Fi **ESP01** module (AT commands) |
| `Serial1`   | **RS485** half-duplex bus (use `set_RS485_TxEn` / `res_RS485_TxEn`) |
| `Serial2`   | **M-Bus** / cellular modem (SERCOM1, RX = 11, TX = 10) |
| `Serial3`   | **SIM800** cellular modem (SERCOM2, RX = 3, TX = 4) |

> `Serial2` and `Serial3` are extra SERCOM UARTs instantiated by the library header. Call their
> `.begin()` **before** `gevino_io_setup()`.

---

## Repository contents

| Path | Description |
|------|-------------|
| [`src/`](src/) | The single-header support library (`gevino_civile_io.h`). |
| [`examples/`](examples/) | Ready-to-flash Arduino sketches. |
| [`docs/`](docs/) | Hardware manual (PDF) and CE declaration. |
| [`AGENTS.md`](AGENTS.md) | Programming guide for LLMs / AI coding agents. |
| [`llms.txt`](llms.txt) | LLM-friendly map of the repository (llmstxt.org convention). |
| [`keywords.txt`](keywords.txt) | Arduino IDE syntax highlighting. |
| [`library.properties`](library.properties) | Arduino library metadata. |

---

## Requirements

- **Arduino IDE** (or arduino-cli).
- **Arduino SAMD core** ("Arduino SAMD Boards" / a core compatible with the GEVINO board).
- Select the board as **Arduino Zero (Native USB Port)**.

The library is **self-contained** — no external dependencies for the core I/O, ADC helpers and
Timer. Some examples use additional libraries (SdFat, Ethernet, U8g2, etc.), noted in each sketch.

## Installation

1. Download the ZIP from GitHub, or clone the repository.
2. In the Arduino IDE: **Sketch → Include Library → Add .ZIP Library…**
3. The examples then appear under **File → Examples → GEVINO Civile**.

## Quick start

```cpp
#include "gevino_civile_io.h"   // the only include you need

void setup() {
  SerialUSB.begin(115200);      // USB-C debug console
  Serial.begin(115200);         // Wi-Fi ESP01
  Serial1.begin(115200);        // RS485
  Serial2.begin(115200);        // M-Bus / modem
  Serial3.begin(115200);        // SIM800
  gevino_io_setup();            // configures all the board I/O (call AFTER Serial2/3.begin())
}

void loop() {
  if (In1) setK1;               // close relay K1 while input 1 is active
  else     resK1;
}
```

> **Important:** the library header instantiates the `Serial2`/`Serial3` SERCOM UARTs and their
> interrupt handlers, so include it in exactly **one** translation unit (your main `.ino`), and call
> `gevino_io_setup()` **after** `Serial2.begin()` / `Serial3.begin()`.

Write **non-blocking, state-based** code (prefer `switch`/`case`, avoid `delay()` in `loop()`).
See [AGENTS.md](AGENTS.md) for the full programming method, RS485/Modbus, M-Bus, modem, Ethernet, SD
and OLED recipes.

## API reference

### Inputs
`In1` … `In4` — read the 12 V digital inputs (`digitalRead`, active = HIGH).

### Relay outputs
- Set: `setK1` … `setK7`
- Reset: `resK1` … `resK7`

### LEDs and RS485
`setLed` / `resLed` (yellow front LED), `setLedRx` / `resLedRx`, `setLedTx` / `resLedTx`,
`set_RS485_TxEn` / `res_RS485_TxEn`, `setResSim800` / `resResSim800`.

### Functions
| Function | Description |
|----------|-------------|
| `gevino_io_setup()` | Configures pins, drive strength, the extra SERCOM UARTs, LEDs, RS485 and resets the SIM800. Call it in `setup()`, after `Serial2/3.begin()`. |
| `testLeds()` | LED / relay power-up sequence for bench testing. |

### SAMD21 ADC helpers
The generic SAMD21 ADC helpers are bundled (`analogReadExtended`, `analogGain`, `analogReference2`,
`analogCalibrate`, `analogPrescaler`, `analogReset`, `analogDifferential`, …) for advanced analog use.

### Timer
A lightweight non-blocking software timer class (`Timer`) based on `millis()` is included — see the
[`Timer`](examples/Timer/Timer.ino) example.

## Examples

| Example | What it shows |
|---------|---------------|
| [`GEVINO_Civile`](examples/GEVINO_Civile/GEVINO_Civile.ino) | Full factory test: inputs, relays, RS485, M-Bus, SIM800, ESP01, Ethernet, RTC, FRAM, SD. |
| [`Timer`](examples/Timer/Timer.ino) | Non-blocking blink of LED and relay using the `Timer` class. |
| [`Oled_Display`](examples/Oled_Display/Oled_Display.ino) | Drawing on the optional OLED display with U8g2. |

## Documentation

The hardware manual and the CE declaration (PDF) are in [`docs/`](docs/).

## Buy / contact

GEVINO PLCs are designed and produced by **GEVA Elettronica**.

- Website: https://www.gevaelettronica.it
- Email: info@gevaelettronica.it

## License

MIT — see [LICENSE](LICENSE). The bundled SAMD21 ADC helpers are derived from Blake Felt's
`ATSAMD21_ADC` and retain their original attribution in the source header.
