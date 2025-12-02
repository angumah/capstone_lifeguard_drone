// gps_driver.cpp
#include "gps_driver.h"
#include <Arduino.h>

bool is_gpgga(const String &s) {
    return s.indexOf(F("GPGGA")) != -1;
}

String nmeaString(Stream &ser) {
  static String nmea = "";
  while (ser.available()) {
    char c = ser.read();

    if (c == '\n') {
      String out = nmea;
      nmea = "";
      return out;
    }

    if (c != '\r') nmea += c;
  }
  return "";
}


void getParts(String out[], const String &gpgga) {
  // Split by comma and get the 6th field
  // Example:
  // $GPGGA,180135.000,4038.0509,N,07422.7163,W,1,06,1.44,...
  //
  // Field index:
  // 0:$GPGGA 1:time 2:lat 3:N/S 4:lon 5:E/W 6:FIX FLAG

  int index = 0;
  String field = "";

  for (int i = 0; i < gpgga.length(); i++) {
    char c = gpgga[i];

    if (c == ',') {
      out[index++] = field;
      Serial.println("Index: " + String(index) + " Val: " + field);
      field = "";
      if (index >= 20){
        break;
      }
    } else {
      field += c;
    }
  }
  if (index < 20) {
    out[index++] = field;
  }
}

bool hasFix(String parts[]){
  int fix = parts[6].toInt();
  Serial.println(fix);
  return (fix > 0);
}

// Convert NMEA ddmm.mmmm → degrees
static float nmea_to_degrees(const String& field) {
    if (field.length() < 4) return NAN;

    int dot = field.indexOf('.');
    int degDigits = (dot > 2) ? dot - 2 : field.length() - 2;
    int degrees = field.substring(0, degDigits).toInt();
    float minutes = field.substring(degDigits).toFloat();
    return degrees + (minutes / 60.0f);
}

uint32_t encodeDeg(float degrees) {
    if (isnan(degrees)) return 0;
    return (uint32_t)(degrees * 10000.0f);  // 4 decimal places
}

float decodeDeg(uint32_t encoded) {
    return ((float)encoded) / 10000.0f;
}


GPSFix parseGPSData(String parts[]){
    GPSFix fix;
    // ----- Fix validity -----
    fix.has_fix = (parts[6].length() > 0 && parts[6].toInt() > 0);
    fix.valid   = fix.has_fix;

    // ----- Time: Convert hhmmss.sss → seconds since midnight -----
    String t = parts[1];
    uint32_t epoch_s = 0;

    if (t.length() >= 6) {
        int hour   = t.substring(0, 2).toInt();
        int minute = t.substring(2, 4).toInt();
        int second = t.substring(4, 6).toInt();
        epoch_s = hour * 3600 + minute * 60 + second;
    }
    fix.epoch_s = epoch_s;

    // ----- Latitude -----
    float lat_deg = nmea_to_degrees(parts[2]);
    fix.lat_mag   = encodeDeg(lat_deg);
    fix.lat_dir   = (parts[3] == "N") ? 0 : 1;  // 0=N, 1=S

    // ----- Longitude -----
    float lon_deg = nmea_to_degrees(parts[4]);
    fix.lon_mag   = encodeDeg(lon_deg);
    fix.lon_dir   = (parts[5] == "E") ? 0 : 1;  // 0=E, 1=W

    // ----- Altitude -----
    fix.altitude_m = (parts[9].length() > 0) ? parts[9].toInt() : 0;

    return fix;
}
