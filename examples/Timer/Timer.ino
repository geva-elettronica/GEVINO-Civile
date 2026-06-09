// Timer example for GEVINO Civile
// Non-blocking software timer (class Timer) bundled in gevino_civile_io.h
//
// Timer behaviour:
//   - reset()      restarts the count; while it keeps being reset() it never fires.
//   - stato()      returns true once the configured time has elapsed since reset().
//   - fronte()     returns true only once (rising edge) when the time elapses.
//   - tempo(ms)    sets the period.
//
// This sketch blinks the yellow front LED every 500 ms and relay K1 every 1000 ms
// WITHOUT delay(), and mirrors input In1 onto relay K2. This is the recommended
// non-blocking, state-based programming style.

#include "gevino_civile_io.h"

Timer blinkLed(500);     // 500 ms period
Timer blinkRelay(1000);  // 1000 ms period
bool ledOn = false;
bool k1On  = false;

void setup() {
  SerialUSB.begin(115200);  // USB-C debug console
  gevino_io_setup();        // configures all the board I/O
  blinkLed.reset();
  blinkRelay.reset();
}

void loop() {
  if (blinkLed.stato()) {              // 500 ms elapsed
    blinkLed.reset();
    ledOn = !ledOn;
    if (ledOn) setLed; else resLed;    // toggle yellow front LED
  }

  if (blinkRelay.stato()) {            // 1000 ms elapsed
    blinkRelay.reset();
    k1On = !k1On;
    if (k1On) setK1; else resK1;       // toggle relay K1
  }

  if (In1) setK2; else resK2;          // mirror input In1 onto relay K2

  // ... add other non-blocking tasks here; never use delay() in loop().
}
