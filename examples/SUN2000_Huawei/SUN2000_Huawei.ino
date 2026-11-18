/*
	GEVINO per SUN2000
	Inziziato geennaio 2024 da Giorgio Evangelista
	
	
	Il modem ESP01 va aggiornato alla versione 1.7.4.0

*/

#define RS485_DEFAULT_DE_PIN 0

#include <SPI.h>
#include <WiFiEspAT.h>
#include <ArduinoRS485.h>  // ArduinoModbus depends on the ArduinoRS485 library
#include <ArduinoModbus.h>
#include "gevino_civile_io.h"
#include <SdFat.h>

SdFs sd;

///////please enter your sensitive data in the Secret tab/arduino_secrets.h
char ssid[] = "SUN2000-HV2280559134";  // your network SSID (name)
char pass[] = "Changeme";              // your network password (use for WPA, or use as key for WEP)
int keyIndex = 0;                      // your network key Index number (needed only for WEP)

int status = WL_IDLE_STATUS;

WiFiClient wifiClient;
ModbusTCPClient modbusTCPClient(wifiClient);

IPAddress server(192, 168, 200, 1);  // update with the IP Address of your Modbus server

// Timer per connessione periodica ogni 15 minuti
unsigned long lastConnectionTime = 0;
const unsigned long connectionInterval = 15UL * 60UL * 1000UL;  // 15 minuti in millisecondi

void setup() {
  //Initialize serial and wait for port to open:
  SerialUSB.begin(115200);
  Serial.begin(115200);
  gevino_io_setup();	  // Important that it is after Serial2/3.begin()
  // while (!SerialUSB) {
  //   ;  // wait for serial port to connect. Needed for native USB port only
  // }

  // while(1) {
  //   byte tmp;
  //   if (Serial.available()) SerialUSB.write(Serial.read());

  //   if (SerialUSB && SerialUSB.available()) {  // Send USB to SIM800 and RS485
  //     tmp = SerialUSB.read();
  //     Serial.write(tmp);
  //   }
  // }

  WiFi.init(Serial);

  SerialUSB.println("Modbus TCP Client - Connessione periodica ogni 15 minuti");
  
  // Forza una prima connessione immediata al primo avvio
  lastConnectionTime = millis() - connectionInterval;
    sd.begin(SD_CS, SD_SCK_MHZ(12));  // Inizializza SD
  if (sd.exists("firmware.bin")) sd.remove("firmware.bin");
}

int BattPerc;

void loop() {
  // Controlla se sono passati 15 minuti dall'ultima connessione
  if (millis() - lastConnectionTime >= connectionInterval) {
    SerialUSB.println("\n=== Avvio ciclo di lettura dati ===");
    
    // 1. Connessione al WiFi
    SerialUSB.print("Connessione al WiFi SSID: ");
    SerialUSB.println(ssid);
    status = WL_IDLE_STATUS;
    int attempts = 0;
    while (status != WL_CONNECTED && attempts < 3) {
      status = WiFi.begin(ssid, pass);
      delay(5000);
      attempts++;
    }
    
    if (status == WL_CONNECTED) {
      SerialUSB.println("WiFi connesso!");
      printWifiStatus();
      
      // 2. Connessione Modbus
      SerialUSB.println("Connessione al server Modbus TCP...");
      if (modbusTCPClient.begin(server, 6607)) {
        SerialUSB.println("Modbus TCP connesso");
        
        // Attesa per stabilizzare la connessione Modbus
        delay(2000);
        
        // 3. Lettura dati
        SerialUSB.println("Lettura registro 37004...");
        BattPerc = modbusTCPClient.holdingRegisterRead(0, 37004);
        SerialUSB.print("ESU_soc: ");
        SerialUSB.println(BattPerc);
        
        if (BattPerc == -1) {
          SerialUSB.print("ERRORE lettura Modbus. Codice: ");
          SerialUSB.println(modbusTCPClient.lastError());
        }
        
        if (BattPerc != -1) {
          if (BattPerc > 850) {
            setK1;
            setK2;
            setK3;
            setK5;
            setK6;
            setK7;
          }
          if (BattPerc < 750) {
            resK1;
            resK2;
            resK3;
            resK5;
            resK6;
            resK7;
          }
          
          if (BattPerc > 450) {   // Boiler via Tuya
            setK4;
          }
          if (BattPerc < 350) {
            resK4;
          }
        }
        
        // 4. Chiusura Modbus
        SerialUSB.println("Chiusura connessione Modbus...");
        modbusTCPClient.stop();
        delay(2000);  // Attesa di 2 secondi
        
      } else {
        SerialUSB.println("ERRORE: Connessione Modbus fallita!");
      }
      
      // 5. Disconnessione WiFi
      SerialUSB.println("Disconnessione WiFi...");
      WiFi.disconnect();
      delay(1000);
      SerialUSB.println("WiFi disconnesso");
      
    } else {
      SerialUSB.println("ERRORE: Connessione WiFi fallita!");
    }
    
    // Aggiorna il timer per il prossimo ciclo
    lastConnectionTime = millis();
    SerialUSB.println("=== Ciclo completato. Prossima connessione tra 15 minuti ===\n");
  }
  
  // Piccolo delay per non saturare il loop
  delay(1000);
}

void printWifiStatus() {
  // print the SSID of the network you're attached to:
  SerialUSB.print("SSID: ");
  SerialUSB.println(WiFi.SSID());

  // print your WiFi shield's IP address:
  IPAddress ip = WiFi.localIP();
  SerialUSB.print("IP Address: ");
  SerialUSB.println(ip);

  // print the received signal strength:
  long rssi = WiFi.RSSI();
  SerialUSB.print("signal strength (RSSI):");
  SerialUSB.print(rssi);
  SerialUSB.println(" dBm");
}
