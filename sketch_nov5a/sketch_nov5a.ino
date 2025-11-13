#include <Arduino.h>

// Pin mappings for Raspberry Pi Pico
static const int picoGP_Pin_TX = 1;  // Pico TX → GPS RX
static const int picoGP_Pin_RX = 2;  // Pico RX → GPS TX
static const int picoGP_Pin_Fix = 5; // GPS FIX Indicator
static const int picoGP_Pin_PPS = 6; // PPS: 1 pulse/second
static const int picoGP_Pin_EN = 7; // GPS Enable pin

void setup() {
  Serial.begin(115200);          // USB Serial for debugging
  Serial1.begin(9600);           // UART1 for GPS (GPIO0 TX, GPIO1 RX on Pico)
  
  delay(3000);
  Serial.println("Starting GPS...");

  pinMode(picoGP_Pin_Fix, INPUT);
  pinMode(picoGP_Pin_PPS, INPUT);
  pinMode(picoGP_Pin_EN, OUTPUT);

  Serial.println("GPS Enabled...");
}

void loop() {
  //continuously read from GPS
  digitalWrite(picoGP_Pin_EN, HIGH);
  String gps_string = getGPSData();
  if (gps_string) {
    Serial.println(gps_string);
  }

  digitalWrite(picoGP_Pin_EN, LOW);
  delay(500);
}

String getGPSData() {
  // return if there is a fix

  if (digitalRead(picoGP_Pin_Fix) == HIGH) {
    static String nmeaString = "";
    while (Serial1.available() > 0) {
      char c = Serial1.read();
      if (c == '\n') {
        nmeaString.trim();
        return nmeaString + '\n';
      } else if (c != '\r') {
        nmeaString += c;
      }
    }
  }
  return "NO FIX\n";
}
