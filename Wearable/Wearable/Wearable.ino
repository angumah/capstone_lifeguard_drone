// wearable_main.ino
#include "gps_driver.h"
#include <Arduino.h>
#include <RadioLib.h>
#include "wearable_comms.h"

// GPS pins (Pico)
static const int PIN_GPS_TX  = 2;
static const int PIN_GPS_RX  = 1;
static const int PIN_GPS_EN  = 7;

// SX1262 pins
static const int NSS_PIN = 0;
static const int DIO1_PIN = 0;
static const int RESET_PIN = 0;
static const int BUSY_PIN = 0;



SX1262* radio_module;
wearable_comms* wearable;

const uint8_t WEARABLE_ID = 42;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== Wearable boot ===");

    pinMode(PIN_GPS_EN, OUTPUT);
    digitalWrite(PIN_GPS_EN, HIGH);

    // Serial1.setRX(PIN_GPS_RX);
    // Serial1.setTX(PIN_GPS_TX);

    Serial1.begin(9600);

    // Module* mod = new Module(NSS_PIN, DIO1_PIN, RESET_PIN, BUSY_PIN); // Enable with Shield Module
    // radio_module = new SX1262(mod);

    // wearable = new wearable_comms(WEARABLE_ID, nullptr);

    // connect to drone
    // wearable->establish_connection();
}

void loop() {
    // handle SYNC/ACKs/etc
    // wearable->process_incoming();

    // time-based TX from schedule

    String gpsData = nmeaString(Serial1);

    if(is_gpgga(gpsData)){

        String parts[20];
        
        getParts(parts, gpsData);

        if (hasFix(parts)) {
            Serial.println("GPS (FIX): " + gpsData);
            GPSFix gps_packet = parseGPSData(parts);
        } else {
            Serial.println("GPS (NO FIX): " + gpsData);
        }
    }
    
    // if (wearable->time_to_transmit()) {
    //     GPSFix fix;
    //     if (get_latest_fix(Serial1, PIN_GPS_FIX, fix)) {
    //         wearable->send_gps_data_reliable(fix);
    //     } else {
    //         Serial.println(F("Wearable: no valid GPS fix"));
    //     }
    //     // small delay so we don't re-send repeatedly in same slot
    //     delay(50);
    // }
}
