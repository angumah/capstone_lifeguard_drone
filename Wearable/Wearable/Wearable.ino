// wearable_main.ino

#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

#include "gps_driver.h"
#include "wearable_comms.h"

// =======================
// Pin Definitions
// =======================

// GPS Pins (wearable, SPI0)
#define GPS_MISO_PIN   0
#define GPS_MOSI_PIN   3
#define GPS_SCK_PIN    2
#define GPS_CS_PIN     1
#define GPS_N_RESET    4   // if wired, can be used to reset GPS

// SX1262 pins (wearable, SPI1)
#define LORA_SCK       10
#define LORA_MOSI      11
#define LORA_MISO      8
#define NSS_PIN        9

#define BUSY_PIN       6
#define RESET_PIN      7
#define LORA_SW        14
#define DIO1_PIN       14
#define DIO2_PIN       13   // debug LED / GPIO

// =======================
// SPI Instances
// =======================
// SPIClassRP2040(spi_inst_t *spi, pin_size_t rx, pin_size_t cs, pin_size_t sck, pin_size_t tx)
SPIClassRP2040 mySPI(spi1, LORA_MISO, NSS_PIN, LORA_SCK, LORA_MOSI);                        // LoRa (SX1262)
SPIClassRP2040 gpsSPI(spi0, GPS_MISO_PIN, GPS_CS_PIN, GPS_SCK_PIN, GPS_MOSI_PIN);          // GPS (u-blox) on SPI0

// =======================
// LoRa / wearable objects
// =======================
SX1262*        radio_module;
wearable_comms* wearable;

const uint8_t WEARABLE_ID = 42;
bool CONNECTED = false;

// Latest good GPGGA line we’ve seen from GPS
String last_gga_sentence;

// =======================
// UBX helpers
// =======================

// Calculate UBX checksum over CLASS..last-payload-byte
void calcChecksum(uint8_t* msg, int len, uint8_t& CK_A, uint8_t& CK_B) {
  CK_A = 0;
  CK_B = 0;
  for (int i = 0; i < len; i++) {
    CK_A += msg[i];
    CK_B += CK_A;
  }
}

// Send UBX message over SPI to GPS (using gpsSPI and GPS_CS_PIN)
void sendUBX(uint8_t* msg, int len) {
  digitalWrite(GPS_CS_PIN, LOW);
  for (int i = 0; i < len; i++) {
    gpsSPI.transfer(msg[i]);
  }
  digitalWrite(GPS_CS_PIN, HIGH);
}

// =======================
// Setup
// =======================
void setup() {
  pinMode(DIO2_PIN, OUTPUT);
  pinMode(GPS_CS_PIN, OUTPUT);
  digitalWrite(GPS_CS_PIN, HIGH);  // deassert CS

  // Optionally control GPS reset if connected
  pinMode(GPS_N_RESET, OUTPUT);
  digitalWrite(GPS_N_RESET, HIGH);   // keep GPS out of reset

  Serial.begin(115200);
  delay(1000);
  Serial.println("=== Wearable boot ===");

  // --- Init SPI buses ---
  mySPI.begin();   // LoRa SPI
  gpsSPI.begin();  // GPS SPI

  // Configure GPS SPI settings
  gpsSPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));

  // =======================
  // 1) Enable NMEA on SPI via CFG-PRT
  // =======================
  // UBX-CFG-PRT (0x06 0x00), length 0x14 (20 bytes)
  // PortID = 3 (SPI), enable UBX+NMEA out on this port
  uint8_t ubxCfgPRT[] = {
    0x06, 0x00,             // CLASS = CFG, ID = PRT
    0x14, 0x00,             // length = 20 bytes
    0x03, 0x00,             // portID=3 (SPI), reserved
    0x00, 0x00,             // txReady (disabled)
    0x00, 0x00, 0x00, 0x00, // mode (ignored for SPI)
    0x00, 0x00,             // reserved
    0x07, 0x00,             // inProtoMask  = UBX + NMEA + RTCM
    0x07, 0x00,             // outProtoMask = UBX + NMEA + RTCM
    0x00, 0x00,             // flags
    0x00, 0x00              // reserved
  };
  uint8_t CK_A, CK_B;
  calcChecksum(ubxCfgPRT, sizeof(ubxCfgPRT), CK_A, CK_B);

  uint8_t msgPRT[sizeof(ubxCfgPRT) + 2];
  msgPRT[0] = 0xB5;
  msgPRT[1] = 0x62;
  memcpy(&msgPRT[2], ubxCfgPRT, sizeof(ubxCfgPRT));
  msgPRT[sizeof(ubxCfgPRT) + 0] = CK_A;
  msgPRT[sizeof(ubxCfgPRT) + 1] = CK_B;

  sendUBX(msgPRT, sizeof(msgPRT));
  Serial.println("UBX CFG-PRT sent (enable NMEA on SPI)");

  // =======================
  // 2) Enable GGA on SPI via CFG-MSG
  // =======================
  // CFG-MSG for NMEA-GxGGA on SPI
  // Class=0x06, ID=0x01, length=8
  // Payload: msgClass=0xF0, msgID=0x00 (GGA), then per-port rates
  uint8_t ubxGGA[] = {
    0x06, 0x01, 0x08, 0x00,
    0xF0, 0x00,   // NMEA GxGGA
    0x00, 0x00,   // I2C
    0x00, 0x01,   // UART1
    0x00, 0x01    // SPI (set to 1 = enabled each cycle)
  };
  calcChecksum(ubxGGA, sizeof(ubxGGA), CK_A, CK_B);

  uint8_t msgGGA[sizeof(ubxGGA) + 2];
  msgGGA[0] = 0xB5;
  msgGGA[1] = 0x62;
  memcpy(&msgGGA[2], ubxGGA, sizeof(ubxGGA));
  msgGGA[sizeof(ubxGGA) + 0] = CK_A;
  msgGGA[sizeof(ubxGGA) + 1] = CK_B;

  sendUBX(msgGGA, sizeof(msgGGA));
  Serial.println("UBX CFG-MSG sent (GGA)");

  // (Optional) Enable RMC, etc, the same way if you want.

  // =======================
  // LoRa / wearable init
  // =======================
  Module* mod = new Module(NSS_PIN, DIO1_PIN, RESET_PIN, BUSY_PIN, mySPI);
  radio_module = new SX1262(mod);

  wearable = new wearable_comms(WEARABLE_ID, radio_module);

  bool INITIALIZED = wearable->startUp();
  if (!INITIALIZED) {
    Serial.println("Wearable Initialization Failed");
    while (true) {
      delay(1000);
    }
  } else {
    Serial.println("Wearable Initialized");
  }
}

// =======================
// Main Loop
// =======================
void loop() {
  // -----------------------
  // Always pull GPS data
  // -----------------------
  String line = readNMEA_SPI(gpsSPI, GPS_CS_PIN);
  if (line.length() > 0) {
    // Debug raw NMEA from GPS
    Serial.print("GPS raw: ");
    Serial.println(line);

    if (valid_gps(line)) {
      last_gga_sentence = line;
      Serial.println("Captured GPGGA sentence.");
    }
  }

  // -----------------------
  // LoRa / Drone link
  // -----------------------
  if (!CONNECTED) {
    Serial.println("Not connected to Drone");
    CONNECTED = wearable->establish_connection(1000);
  }

  if (CONNECTED) {
    // Handle SYNC / ACKs, etc.
    wearable->process_incoming();

    // Time-based TX from schedule
    if (wearable->time_to_transmit()) {
      digitalWrite(DIO2_PIN, HIGH);
      Serial.println("=== TX SLOT ACTIVE ===");

      if (last_gga_sentence.length() == 0) {
        Serial.println("No GPS available yet, skipping TX.");
      } else {
        String parts[20];
        getParts(parts, last_gga_sentence);

        // hasFix(parts)
        if (true) {
          Serial.println("GPS (FIX): " + last_gga_sentence);
          GPSFix gps_packet = parseGPSData(parts);
          wearable->send_gps_data_reliable(gps_packet);
        } else {
          Serial.println("GPS (NO FIX): " + last_gga_sentence);
        }
      }

      digitalWrite(DIO2_PIN, LOW);
    }
  }
}
