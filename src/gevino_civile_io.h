#ifndef _GEVINO_CIVILE_IO_H_
#define _GEVINO_CIVILE_IO_H_

/*
  GEVINO Civile - single-header support library
  GEVA Elettronica - https://www.gevaelettronica.it

  Home/building-automation PLC based on the Microchip SAMD21 (ARM Cortex-M0+),
  Arduino Zero compatible. This single header bundles everything the board needs:

    1. Low-level SAMD21 ADC helpers        (originally ATSAMD21_ADC.h, Blake Felt)
    2. Serial2 / Serial3 (extra SERCOM UARTs) and their ISRs
    3. Pin definitions and I/O macros      (GEVA Elettronica)
    4. Board setup and self-test routines  (GEVA Elettronica)
    5. A lightweight Timer class           (GEVA Elettronica)

  Usage:
    #include "gevino_civile_io.h"   // this is the only include you need

  IMPORTANT:
    - This header instantiates the Serial2/Serial3 SERCOM UART objects and their
      interrupt handlers, so it must be included in exactly ONE translation unit
      (your main .ino sketch).
    - Call gevino_io_setup() in setup(), AFTER Serial2.begin()/Serial3.begin().
    - Do NOT initialise the I/O yourself: gevino_io_setup() does it for you.

  Hardware revision switch:
    The library targets the current GEVINO Civile (v1.4) by default. To build for
    the older v1.2 hardware, define `for_v1_2` before including this header, e.g.:

        #define for_v1_2
        #include "gevino_civile_io.h"

    The only pin that changes is the RS485 transmit-enable: pin 2 on v1.4, A0 on v1.2.

  Changelog
    22/11/2022  More output current on some pins (DRVSTR).
    08/06/2026  Merged the v1.2 header, ATSAMD21_ADC.h and the Timer class into this
                single header; the v1.2 hardware is now selected with `for_v1_2`.
*/

#include <Arduino.h>        // required before wiring_private.h
#include "wiring_private.h" // pinPeripheral() function

// =============================================================================
// 1. Low-level SAMD21 ADC helpers
//    Originally ATSAMD21_ADC.h by Blake Felt. Generic SAMD21 ADC utilities
//    (8..16 bit, gain, reference, calibration, differential mode). Marked
//    `inline` so the header stays safe to include.
// =============================================================================

#ifndef ADC_CTRLB_RESSEL_12BIT_Val
#define ADC_CTRLB_RESSEL_8BIT_Val   0x03
#define ADC_CTRLB_RESSEL_10BIT_Val  0x02 // default by Arduino
#define ADC_CTRLB_RESSEL_12BIT_Val  0x00
#endif
#define ADC_CTRLB_RESSEL_16BIT_Val  0x01 // used for averaging mode output

#define ADC_PIN_TEMP                0x18 // positive mux, pg 870
#define ADC_PIN_BANDGAP             0x19
#define ADC_PIN_SCALEDCOREVCC       0x1A
#define ADC_PIN_SCALEDIOVCC         0x1B
#define ADC_PIN_DAC                 0x1C

#define ADC_PIN_GND                 0x18 // negative mux, pg 869
#define ADC_PIN_IOGND               0x19

#define ADC_GAIN_1                  0x00 // pg 868
#define ADC_GAIN_2                  0x01
#define ADC_GAIN_4                  0x02
#define ADC_GAIN_8                  0x03
#define ADC_GAIN_16                 0x04
#define ADC_GAIN1_DIV2              0x0F // default by Arduino

#define ADC_REF_INT1V               0x00 // 1.0V reference, pg 861
#define ADC_REF_INTVCC0             0x01 // 1/1.48 VDDANA
#define ADC_REF_INTVCC1             0x02 // 1/2 VDDANA (only for VDDANA > 2.0V) // default
#define ADC_REF_VREFA               0x03 // external reference
#define ADC_REF_VREFB               0x04 // external reference

#define ADC_PRESCALER_DIV4          0x00 // pg 864
#define ADC_PRESCALER_DIV8          0x01
#define ADC_PRESCALER_DIV16         0x02
#define ADC_PRESCALER_DIV32         0x03
#define ADC_PRESCALER_DIV64         0x04
#define ADC_PRESCALER_DIV128        0x05
#define ADC_PRESCALER_DIV256        0x06
#define ADC_PRESCALER_DIV512        0x07 // Arduino default

// NVM Software Calibration Area Mapping, pg 32. Address starting at NVMCTRL_OTP4.
#define NVM_ADC_LINEARITY_POS         27
#define NVM_ADC_LINEARITY_SIZE         8
#define NVM_ADC_BIASCAL_POS           35
#define NVM_ADC_BIASCAL_SIZE           3

// Wait for synchronization of registers between the clock domains
static __inline__ void syncADC() __attribute__((always_inline, unused));
static void syncADC() {
  while(ADC->STATUS.bit.SYNCBUSY == 1);
}
static __inline__ void syncDAC() __attribute__((always_inline, unused));
static void syncDAC() {
  while (DAC->STATUS.bit.SYNCBUSY == 1);
}

// Allows the ADC to read 8/10/12 bits normally or 13..16 bits via oversampling.
inline uint8_t analogReadExtended(uint8_t bits) {
  switch(bits) {
    case 8:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_8BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x0;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x0;
      return 0;
    case 10:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_10BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x0;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x0;
      return 0;
    case 12:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_12BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x0;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x0;
      return 0;
    case 13:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_16BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x1;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x2;
      return 0;
    case 14:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_16BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x2;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x4;
      return 0;
    case 15:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_16BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x1;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x6;
      return 0;
    case 16:
      ADC->CTRLB.bit.RESSEL = ADC_CTRLB_RESSEL_16BIT_Val;
      ADC->AVGCTRL.bit.ADJRES = 0x0;
      ADC->AVGCTRL.bit.SAMPLENUM = 0x8;
      return 0;
    default:
      return -1;
  }
}

// returns the internal ADC channel of the specified Arduino pin
inline uint8_t internalPinValue(uint8_t pin) {
  return g_APinDescription[pin].ulADCChannelNumber;
}

// reads the difference between two pins (single conversion, blocking)
inline int16_t analogDifferential(uint8_t pin_pos, uint8_t pin_neg) {
  if(pin_pos<A0) pin_pos += A0;
  if(pin_neg<A0) pin_neg += A0;

  if((g_APinDescription[pin_neg].ulADCChannelNumber>0x07) && (pin_neg<ADC_PIN_GND)) {
    return 0;
  }

  uint32_t value_read = 0;

  pinPeripheral(pin_pos, PIO_ANALOG);
  pinPeripheral(pin_neg, PIO_ANALOG);

  if((pin_pos == A0) || (pin_neg == A0)) { // Disable DAC
    syncDAC();
    DAC->CTRLA.bit.ENABLE = 0x00;
    syncDAC();
  }

  syncADC();
  ADC->INPUTCTRL.bit.MUXPOS = g_APinDescription[pin_pos].ulADCChannelNumber;
  ADC->INPUTCTRL.bit.MUXNEG = g_APinDescription[pin_neg].ulADCChannelNumber;

  syncADC();
  ADC->CTRLA.bit.ENABLE = 0x01;
  ADC->CTRLB.bit.DIFFMODE = 1;

  syncADC();
  ADC->SWTRIG.bit.START = 1;

  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
  syncADC();

  ADC->SWTRIG.bit.START = 1; // restart, as changing inputs messes up first conversion

  while(ADC->INTFLAG.bit.RESRDY == 0);
  value_read = ADC->RESULT.reg;

  syncADC();
  ADC->CTRLA.bit.ENABLE = 0x00;
  ADC->CTRLB.bit.DIFFMODE = 0;
  ADC->INPUTCTRL.bit.MUXNEG = ADC_PIN_GND;
  syncADC();

  return value_read;
}

// raw differential read: no error checking, no pin reconfiguration, no DAC handling
inline int16_t analogDifferentialRaw(uint8_t mux_pos, uint8_t mux_neg) {
  uint32_t value_read = 0;

  syncADC();
  ADC->INPUTCTRL.bit.MUXPOS = mux_pos;
  ADC->INPUTCTRL.bit.MUXNEG = mux_neg;

  syncADC();
  ADC->CTRLA.bit.ENABLE = 0x01;
  ADC->CTRLB.bit.DIFFMODE = 1;

  syncADC();
  ADC->SWTRIG.bit.START = 1;

  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
  syncADC();

  ADC->SWTRIG.bit.START = 1;

  while(ADC->INTFLAG.bit.RESRDY == 0);
  value_read = ADC->RESULT.reg;

  syncADC();
  ADC->CTRLA.bit.ENABLE = 0x00;
  ADC->CTRLB.bit.DIFFMODE = 0;
  ADC->INPUTCTRL.bit.MUXNEG = ADC_PIN_GND;
  syncADC();

  return value_read;
}

// sets the gain of the ADC (pg 868)
inline void analogGain(uint8_t gain) {
  syncADC();
  ADC->INPUTCTRL.bit.GAIN = gain;
  syncADC();
}

// calibrates bias and linearity from the NVM software calibration area (pg 32, 882)
inline void analogCalibrate() {
  syncADC();
  uint32_t adc_linearity = (*((uint32_t *)(NVMCTRL_OTP4)
          + (NVM_ADC_LINEARITY_POS / 32))
          >> (NVM_ADC_LINEARITY_POS % 32))
          & ((1 << NVM_ADC_LINEARITY_SIZE) - 1);

  uint32_t adc_biascal = (*((uint32_t *)(NVMCTRL_OTP4)
          + (NVM_ADC_BIASCAL_POS / 32))
          >> (NVM_ADC_BIASCAL_POS % 32))
          & ((1 << NVM_ADC_BIASCAL_SIZE) - 1);

  ADC->CALIB.bit.LINEARITY_CAL = adc_linearity;
  ADC->CALIB.bit.BIAS_CAL = adc_biascal;
  syncADC();
}

// sets the analog reference voltage with all available options (pg 861)
inline void analogReference2(uint8_t ref) {
  syncADC();
  ADC->REFCTRL.bit.REFSEL = ref;
  syncADC();
}

// enables reference buffer offset compensation (pg 861)
inline void analogReferenceCompensation(uint8_t val) {
  if(val>0) val = 1;
  syncADC();
  ADC->REFCTRL.bit.REFCOMP = val;
  syncADC();
}

// sets the ADC clock prescaler relative to the peripheral clock (pg 864)
inline void analogPrescaler(uint8_t val) {
  syncADC();
  ADC->CTRLB.bit.PRESCALER = val;
  syncADC();
}

// resets the ADC (pg 860)
inline void analogReset() {
  syncADC();
  ADC->CTRLA.bit.SWRST = 1;
  while(ADC->CTRLA.bit.SWRST==1);
  syncADC();
}

// =============================================================================
// 2. Extra SERCOM UARTs: Serial2 (M-Bus / modem) and Serial3 (SIM800)
//    These instantiate global objects and ISRs -> include this header once.
// =============================================================================
Uart Serial2 (&sercom1, 11, 10, SERCOM_RX_PAD_0, UART_TX_PAD_2);
void SERCOM1_Handler()  {   Serial2.IrqHandler(); }
Uart Serial3 (&sercom2, 3, 4, SERCOM_RX_PAD_1, UART_TX_PAD_0);
void SERCOM2_Handler()  {   Serial3.IrqHandler(); }

// =============================================================================
// 3. Pin definitions and I/O macros (GEVA Elettronica)
//    4 digital 12V inputs, up to 7 relay/outputs (K1..K7), on-board LEDs,
//    RS485 transmit-enable, SIM800 reset and the SD / Ethernet chip-selects.
// =============================================================================

#define In1  digitalRead(A1)
#define In2  digitalRead(A2)
#define In3  digitalRead(A3)
#define In4  digitalRead(A4)

#define K1 6
#define K2 7
#define K3 8
#define K4 9
#define K5 42  // PA03
#define K6 38  // PA13
#define K7 A5

#define LedRx_name  25
#define LedTx_name  26
#define ResSim800   27  // PA28
#define SD_CS  12
#define ETH_CS 5
#define Mbus_Bt_Tx 10   // Serial2 TX (M-Bus / modem)
#define Mbus_Bt_Rx 11   // Serial2 RX (M-Bus / modem)

// RS485 transmit-enable pin: pin 2 on v1.4, A0 on the older v1.2 hardware.
#ifdef for_v1_2
  #define Rs485_TxEn  A0
#else
  #define Rs485_TxEn  2
#endif

#define setK1 digitalWrite(K1, HIGH)
#define resK1 digitalWrite(K1, LOW)
#define setK2 digitalWrite(K2, HIGH)
#define resK2 digitalWrite(K2, LOW)
#define setK3 digitalWrite(K3, HIGH)
#define resK3 digitalWrite(K3, LOW)
#define setK4 digitalWrite(K4, HIGH)
#define resK4 digitalWrite(K4, LOW)
#define setK5 digitalWrite(K5, HIGH)
#define resK5 digitalWrite(K5, LOW)
#define setK6 digitalWrite(K6, HIGH)
#define resK6 digitalWrite(K6, LOW)
#define setK7 digitalWrite(K7, HIGH)
#define resK7 digitalWrite(K7, LOW)

#define setLed  digitalWrite(LED_BUILTIN, HIGH) // Yellow front Led
#define resLed  digitalWrite(LED_BUILTIN, LOW)  // Yellow front Led
#define setLedRx  digitalWrite(LedRx_name, LOW)
#define resLedRx  digitalWrite(LedRx_name, HIGH)
#define setLedTx  digitalWrite(LedTx_name, LOW)
#define resLedTx  digitalWrite(LedTx_name, HIGH)
#define setResSim800  digitalWrite(ResSim800, LOW)
#define resResSim800  digitalWrite(ResSim800, HIGH)
#define res_RS485_TxEn    digitalWrite(Rs485_TxEn, LOW)
#define set_RS485_TxEn    digitalWrite(Rs485_TxEn, HIGH)

// =============================================================================
// 4. Board setup and self-test (GEVA Elettronica)
//    Call gevino_io_setup() in setup(), AFTER Serial2.begin()/Serial3.begin().
// =============================================================================
void gevino_io_setup( void ){

//  Assign pins 10 & 11 SERCOM functionality (Serial2)
  pinPeripheral(10, PIO_SERCOM);
  pinPeripheral(11, PIO_SERCOM);
//  Assign pins 3 & 4 SERCOM functionality (Serial3)
  pinPeripheral(3, PIO_SERCOM_ALT);
  pinPeripheral(4, PIO_SERCOM_ALT);

  PORT->Group[PORTB].PINCFG[37].bit.DRVSTR = 1;  // More current on output pin Serial-Tx
  PORT->Group[PORTA].PINCFG[10].bit.DRVSTR = 1;  // More current on output pin Serial1-Tx
  PORT->Group[PORTA].PINCFG[18].bit.DRVSTR = 1;  // More current on output pin Serial2-Tx
  PORT->Group[PORTA].PINCFG[8].bit.DRVSTR = 1;   // More current on output pin Serial3-Tx
  PORT->Group[PORTA].PINCFG[22].bit.DRVSTR = 1;  // More current on output pin SDA
  PORT->Group[PORTA].PINCFG[23].bit.DRVSTR = 1;  // More current on output pin SCL
  PORT->Group[PORTB].PINCFG[10].bit.DRVSTR = 1;  // More current on output pin MOSI
  PORT->Group[PORTB].PINCFG[11].bit.DRVSTR = 1;  // More current on output pin SCK
  PORT->Group[PORTA].PINCFG[19].bit.DRVSTR = 1;  // More current on output pin D12 cs-SD
  PORT->Group[PORTA].PINCFG[15].bit.DRVSTR = 1;  // More current on output pin D5 cs-Eth

  pinMode(Rs485_TxEn, OUTPUT);       // TxEnable RS485
  res_RS485_TxEn;

  pinMode(A1, INPUT); // In01
  pinMode(A2, INPUT); // In02
  pinMode(A3, INPUT); // In03
  pinMode(A4, INPUT); // In04

// Define Output
  pinMode(K1, OUTPUT);       // Set K1 digital pin as Output
  pinMode(K2, OUTPUT);
  pinMode(K3, OUTPUT);
  pinMode(K4, OUTPUT);
  pinMode(K5, OUTPUT);
  pinMode(K6, OUTPUT);
  pinMode(K7, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT); // Yellow front Led
  pinMode(ResSim800, OUTPUT);

  resK1;
  resK2;
  resK3;
  resK4;
  resK5;
  resK6;
  resK7;

  setResSim800;
  delay(300);
  resResSim800;
}

void testLeds( void ){       // Turns on most of the LEDs / relays for bench testing
// Serial2 (M-Bus) pins idle high
  pinMode(Mbus_Bt_Tx, OUTPUT);
  digitalWrite(Mbus_Bt_Tx, HIGH);
  pinMode(Mbus_Bt_Rx, OUTPUT);
  digitalWrite(Mbus_Bt_Rx, HIGH);

// RS485 Tx enable
  pinMode(Rs485_TxEn, OUTPUT);
  set_RS485_TxEn;

// Serial1 (RS485) Tx/Rx LEDs
  pinMode(0, OUTPUT);
  digitalWrite(0, LOW);        // Tx Led
  delay(200);
  digitalWrite(0, HIGH);

  pinMode(1, OUTPUT);
  digitalWrite(1, LOW);        // Rx Led
  delay(200);
  digitalWrite(1, HIGH);

  res_RS485_TxEn;

// Serial2 (M-Bus) Tx/Rx LEDs
  digitalWrite(Mbus_Bt_Tx, LOW);
  delay(200);
  digitalWrite(Mbus_Bt_Tx, HIGH);

  digitalWrite(Mbus_Bt_Rx, LOW);
  delay(200);
  digitalWrite(Mbus_Bt_Rx, HIGH);

  pinMode(LED_BUILTIN, OUTPUT); // Yellow front Led
  setLed;
  delay(200);
  resLed;

  pinMode(26, OUTPUT); // Tx Led
  digitalWrite(26, LOW);
  delay(200);
  digitalWrite(26, HIGH);

  pinMode(25, OUTPUT); // Rx Led
  digitalWrite(25, LOW);
  delay(200);
  digitalWrite(25, HIGH);

  pinMode(A1, OUTPUT); // In01 LED
  digitalWrite(A1, HIGH);
  delay(200);
  digitalWrite(A1, LOW);

  pinMode(A2, OUTPUT); // In02 LED
  digitalWrite(A2, HIGH);
  delay(200);
  digitalWrite(A2, LOW);

  pinMode(A3, OUTPUT); // In03 LED
  digitalWrite(A3, HIGH);
  delay(200);
  digitalWrite(A3, LOW);

  pinMode(A4, OUTPUT); // In04 LED
  digitalWrite(A4, HIGH);
  delay(200);
  digitalWrite(A4, LOW);

  pinMode(K1, OUTPUT);       // Set K1 digital pin as Output
  setK1;
  delay(200);
  resK1;

  pinMode(K2, OUTPUT);
  setK2;
  delay(200);
  resK2;

  pinMode(K3, OUTPUT);
  setK3;
  delay(200);
  resK3;

  pinMode(K4, OUTPUT);
  setK4;
  delay(200);
  resK4;

  pinMode(K5, OUTPUT);
  setK5;
  delay(200);
  resK5;

  pinMode(K6, OUTPUT);
  setK6;
  delay(200);
  resK6;

  pinMode(K7, OUTPUT);
  setK7;
  delay(200);
  resK7;

  delay(200);

// All On
  setLed;
  digitalWrite(26, LOW);
  digitalWrite(25, LOW);
  digitalWrite(A1, HIGH);
  digitalWrite(A2, HIGH);
  digitalWrite(A3, HIGH);
  digitalWrite(A4, HIGH);
  setK1;
  setK2;
  setK3;
  setK4;
  setK5;
  setK6;
  setK7;

  delay(2000);

// All Off
  resLed;
  digitalWrite(26, HIGH);
  digitalWrite(25, HIGH);
  digitalWrite(A1, LOW);
  digitalWrite(A2, LOW);
  digitalWrite(A3, LOW);
  digitalWrite(A4, LOW);
  resK1;
  resK2;
  resK3;
  resK4;
  resK5;
  resK6;
  resK7;

// Restore the 4 inputs as inputs after the test
  pinMode(A1, INPUT);
  pinMode(A2, INPUT);
  pinMode(A3, INPUT);
  pinMode(A4, INPUT);
}

// =============================================================================
// 5. Timer class (GEVA Elettronica - Giorgio Evangelista)
//    Simple non-blocking software timer based on millis().
//
//    Behaviour:
//      - While it keeps being reset(), it never fires.
//      - Once the set time elapses without being reset, it fires.
//
//    See the Timer example.
// =============================================================================
class Timer
{
  public:
    Timer( unsigned long _t ){ _Time = _t; _Timer = millis()+_Time; };
    Timer() {_Timer = millis();}
    void reset(void){ _Timer = millis(); }
    void set(void){ _Timer = millis() + _Time; }
    bool stato(void){ return ( millis() - _Timer >= _Time ); }
    bool fronte(void){
	  if ( !ff && ( millis() - _Timer >= _Time )){
		  ff = 1;
		  return 1;
	  }else{
		  if ( millis() - _Timer <= _Time ) ff=0;
		  return 0;
	  }
	}
    void tempo(unsigned long _t){ _Time = _t; _Timer = millis()+_t;}

  private:
    unsigned long _Time;
    unsigned long _Timer;
	bool ff = 0;
};

#endif // _GEVINO_CIVILE_IO_H_
