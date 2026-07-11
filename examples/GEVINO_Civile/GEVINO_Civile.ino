// TEST IO for GEVINO civile v 1.1
// 11/09/2018   Giorgio Evangelista 

// Install "Arduino SAMD board"
// Use Arduino Zero Native Port
// Or add gevino device (See "Arduino IDE" folder)

// github.com/ekstrand/ESP8266wifi
// install eeprom library https://github.com/cmaglie/FlashStorage
// Install SdFat

//#define A7670E_Test

#include "gevino_civile_io.h"

#include <SPI.h>
#include "SdFat.h"
SdFat sd;

// RTC
#include <Wire.h>
#include <DS3231.h>
DS3231 ck;
RTCDateTime dt;

// W5500
//#include <SPI.h>
#include <Ethernet.h>
byte mac[] = {  0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 199);
EthernetServer server(80);

// For 32bit fram
// https://github.com/RobTillaart/FRAM_I2C
// For 16 bit fram use 
// FRAM fram;
#include "FRAM.h"
FRAM32 fram32;
FRAM fram16;

String a;
int tmp;
unsigned long Timer;

void setup() {

  pinMode(Mbus_Bt_Tx, OUTPUT);
  digitalWrite(Mbus_Bt_Tx, HIGH);
  pinMode(Mbus_Bt_Rx, INPUT_PULLUP);

  Serial.begin(115200);    // ESP01 WiFi
  Serial1.setTimeout(300);
  Serial1.begin(115200);   // RX485
  Serial2.begin(115200);     // A7672 - M-BUS
  Serial3.begin(115200);   // SIM8000
  Serial3.setTimeout(300);
  SerialUSB.begin(115200); 
  delay(100);

  gevino_io_setup();	  // Important that it is after Serial2/3.begin()
  delay(500);
  SerialUSB.println("Test GEVINO Civile\n\n");


  SerialUSB.println("Test A7672");
//  while(1){
  Serial2.println("AT");                            // For AutoBaud
//}
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial2.println("ATE1");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial2.println("ATI");

  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial2.println("AT+CMEE=2");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial2.println("AT+cpin?");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();

  Serial2.println("AT+CREG?");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();

  Serial2.println("AT+CSQ");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();

  #ifdef A7670E_Test
  do {
    SIM800L.println("AT+CREG?");
    WaitForOk("OK");
    if (strstr(Reply, "+CREG: 0,1")) {
      if (!CGREG) SerialUSB.println("Network Registered");
      CGREG = 1;
    }
    if (strstr(Reply, "+CREG: 0,0") || strstr(Reply, "+CREG: 0,2")) {
      if (CGREG) SerialUSB.println("Network Unregistered SIM");
      CGREG = 0;
    }
  } while (!CGREG);

  SIM800L.print("AT+CGDCONT=1,\"IP\",\"");
  SIM800L.print(_APN);
  SIM800L.println("\"");
  WaitForOk("OK");

  SIM800L.println("AT+CGACT=1,1");  // open connection
  WaitForOk("OK");

    do {
    SIM800L.println("AT+CGACT?");  // Check data connection
    WaitForOk("OK");
    if (strstr(Reply, "+CGACT: 1,1")) SerialUSB.println("Data Connection Ok");
    else SerialUSB.println("Data Connection Fail");
  } while (!strstr(Reply, "+CGACT: 1,1"));

  SIM800L.println("AT+COPS?");        // network registration
  WaitForOk("OK");

  SIM800L.println("AT+CGNSSPWR=1,1");  // PowerOn GPS
  WaitForOk("READY!");
  
  SIM800L.println("AT+CGNSSMODE=3");  // all GNSS constellations
  WaitForOk("OK");
  
  SIM800L.println("AT+CGNSSNMEA?");   // Configure NMEA sentence type
  WaitForOk("OK");

  SIM800L.println("AT+CAGPS");   // download AGPS data
  WaitForOk("OK");
  WaitForOk("success");

#endif  



// Mbus
  Serial2.begin(2400, SERIAL_8E1);     // M-BUS
  byte SND_NKE[]  = {0x10, 0x40, 0xFE, 0x3E, 0x16};   // Build the SND_NKE command for address 254
  byte res = 0;
  Serial2.write(SND_NKE,5); // Send the command; expect ACK = 0xE5
  unsigned long nTimer = millis();
  while(millis() - nTimer < 2000){
    if(Serial2.available()){
      byte ACK = Serial2.read();
      if(ACK == 0xE5){
        res = 1;
        break;
      }
    }
  }
  if( res ) SerialUSB.println("MBUS Ok");
  else SerialUSB.println("MBUS Fail");

// W5500
  Ethernet.init(ETH_CS);
  if( Ethernet.begin(mac) ) SerialUSB.println("ETH OK"); 
  else  SerialUSB.println("ETH FAIL");

// Test RTC
  ck.begin();
  if( ck.isReady() ) SerialUSB.println("RTC OK"); 
  else  SerialUSB.println("RTC FAIL");

    // Test Fram
  byte i32 = fram32.begin(0x50);
  byte i16 = fram16.begin(0x50);  
  if (!i32){
    SerialUSB.println("Found 32bit I2C FRAM");
  }else if (!i16){
    SerialUSB.println("Found 16bit I2C FRAM");
  }else{
    SerialUSB.println("Not Found I2C FRAM");
  }

  // Copy f.bin on firmware.bin
  SdFile myOrigFile, myDestFile;
//  if( sd.begin(12, SD_SCK_MHZ(25) ) )
  if( sd.begin(SD_CS) ){
    SerialUSB.println("SD Done");
    if (sd.exists("f.bin")){    
      SerialUSB.println("Copy f.bin on firmware.bin");
      if(  myOrigFile.open("f.bin", FILE_READ) && myDestFile.open("firmware.bin", FILE_WRITE))  {
        size_t n; 
        uint8_t buf[64];
        while ((n = myOrigFile.read(buf, sizeof(buf))) > 0) {
          myDestFile.write(buf, n);
        }
        myOrigFile.close();
        myDestFile.close();      
        SerialUSB.println(" Copy Done");
        n = 0;
        do{
          resLed; resK1; resK2; resK3; resK4; resK5; resK6; resK7;
          delay(100);
          setLed; setK1; setK2; setK3; setK4; setK5; setK6; setK7;
          delay(100);
      }while( ++n < 10);
        delay(500);
      }else SerialUSB.println("Copy Not Done");
    }
  }else SerialUSB.println("SD Fail");  

  delay(3000);  
  SerialUSB.println("SIM800");
  Serial3.println("AT");                            // For AutoBaud
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial3.println("ATI");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial3.println("AT+CMEE=2");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial3.println("AT+cpin?");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();

  Serial.println("AT");                            // For AutoBaud
  SerialUSB.println("ESP01");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();
  Serial.println("AT+GMR");
  Timer = millis();
  while(millis() - Timer < 500) SerialCopy();

  testLeds();

}

void loop() {

  SerialCopy();

  if( In1 ) setLed;
  else resLed;

  if( In1 ) setK2; 
  else resK2;

  if( In2 ) setK3; 
  else resK3; 

  if( In3 ) setK4;
  else resK4;

  if( In4 ) setK5;
  else if(!In1) resK5;

  if( In3 ) setK6;
  else if(!In1) resK6;

  if( In2 ) setK7; 
  else if(!In1) resK7; 
  
  if( In1 ){ setK1; setK6; setK7; }
  else resK1;

  if (SERCOM0->USART.INTFLAG.bit.TXC){   //Remove Tx Enable when the last character has been sent out.
    res_RS485_TxEn;
    SERCOM0->USART.INTFLAG.bit.TXC = 1;    
  }
}

void SerialCopy( void ){
  byte tmp;

  if( Serial.available()  )  SerialUSB.write(Serial.read());
  if( Serial1.available() )  SerialUSB.write(Serial1.read());
  if( Serial2.available() )  SerialUSB.write(Serial2.read());
  if( Serial3.available() )  SerialUSB.write(Serial3.read());
  if( SerialUSB && SerialUSB.available() ) {  // Send USB to SIM800 and RS485
    tmp = SerialUSB.read();
    set_RS485_TxEn;
    Serial.write(tmp);
    Serial1.write(tmp);
    Serial2.write(tmp);
    Serial3.write(tmp);
  }
}
