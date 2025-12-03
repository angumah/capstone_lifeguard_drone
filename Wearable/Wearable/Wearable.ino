// wearable_main.ino
#include "gps_driver.h"
#include <Arduino.h>
#include <RadioLib.h>
#include "wearable_comms.h"

// GPS pins (Pico)
static const int PIN_GPS_EN  = 17;

// SX1262 pins
#define LORA_SCK 2
#define LORA_MOSI 3

#define LORA_MISO 4
#define NSS_PIN 5


#define BUSY_PIN 6
#define RESET_PIN 7
#define LORA_SW 14
#define DIO1_PIN 15



SPIClassRP2040 mySPI(spi0, LORA_MISO, NSS_PIN, LORA_SCK, LORA_MOSI);


SX1262* radio_module;
wearable_comms* wearable;

const uint8_t WEARABLE_ID = 42;
bool CONNECTED = false;

void setup() {
    Serial.begin(115200);
    delay(1000);


    Serial.println("=== Wearable boot ===");

    pinMode(PIN_GPS_EN, OUTPUT);
    digitalWrite(PIN_GPS_EN, HIGH);


    Serial1.begin(9600);

    mySPI.begin();

    Module* mod = new Module(NSS_PIN, DIO1_PIN, RESET_PIN, BUSY_PIN, mySPI); // Enable with Shield Module
    radio_module = new SX1262(mod);

    wearable = new wearable_comms(WEARABLE_ID, radio_module);

    bool INITIALIZED = wearable->startUp();
    if (!INITIALIZED){
        Serial.println("Wearable Initialization Failed");
        exit(1);
    } else {
        Serial.println("Wearable Initialized");
    }
}

void loop() {
    
    if(!CONNECTED) {
        Serial.println("Not connected to Drone");
        CONNECTED = wearable->establish_connection(1000);
    }
    if(CONNECTED){
        // handle SYNC/ACKs/etc
        wearable->process_incoming();

        // time-based TX from schedule
        if (wearable->time_to_transmit()) {
            String gpsData = nmeaString(Serial1);
            if(is_gpgga(gpsData)){
                String parts[20];
                getParts(parts, gpsData);
                if (hasFix(parts)) {
                    Serial.println("GPS (FIX): " + gpsData);
                    GPSFix gps_packet = parseGPSData(parts);
                    wearable->send_gps_data_reliable(gps_packet); 
                } else {
                    Serial.println("GPS (NO FIX): " + gpsData);
                }
            }
            // small delay so we don't re-send repeatedly in same slot
            delay(50);
        }
    }
}
