// drone_main.ino
#include "gps_driver.h"
#include <Arduino.h>
#include <RadioLib.h>
#include "drone_comms.h"

// SX1262 pins
#define NSS_PIN   PA8
#define DIO1_PIN  PB4
#define RESET_PIN PA0
#define BUSY_PIN  PB3

SX1262*     radio_module;
drone_comms* drone;

const uint8_t DRONE_ID = 135;

unsigned long last_sync_ms = 0;

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println(F("=== Drone boot ==="));

    Module* mod = new Module(NSS_PIN, DIO1_PIN, RESET_PIN, BUSY_PIN);
    radio_module = new SX1262(mod);

    drone = new drone_comms(DRONE_ID, radio_module);

    bool INITIALIZED = drone->startUp();

    if (!INITIALIZED){
        Serial.println("Drone Initialization Failed");
        exit(1);
    } else {
        Serial.println("Drone Initialized");
    }

}

void loop() {
    // handle all radio traffic
    drone->process_incoming();

    // periodic SYNC
    if (millis() - last_sync_ms > drone->get_period()) {
        drone->send_sync_to_all();
        last_sync_ms = millis();
    }

    // timeout check (e.g., 15 s of silence)
    drone->check_timeouts(15000);
}
