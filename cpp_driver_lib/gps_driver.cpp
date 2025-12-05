// gps_driver.cpp
#include "gps_driver.h"
#include <Arduino.h>

bool valid_gps(const String &s) {
    return (s.indexOf(F("GNGGA")) != -1 || s.indexOf(F("GPGGA")) != -1);
}

String readNMEA(Stream &ser) {
  unsigned long t0 = millis();
  String line = "";

  while (millis() - t0 < 250) {  // wait up to 250 ms
    while (ser.available()) {
      char c = ser.read();

      if (c == '\n') {
        return line;
      }

      if (c != '\r') line += c;
    }
  }
  return "";  // nothing received in 250 ms
}


String readNMEA_SPI(SPIClass &spi, int csPin) {
    static String line = "";
    const int MAX_LINE = 256;  // Safety limit
    
    digitalWrite(csPin, LOW);
    
    // Read until we find a complete line OR hit reasonable limit
    for (int bytesRead = 0; bytesRead < 150; bytesRead++) {
        uint8_t c = spi.transfer(0x00);
        
        // Ignore padding bytes
        if (c == 0xFF || c == 0x00) {
            continue;
        }
        
        // End of line - return complete sentence
        if (c == '\n') {
            digitalWrite(csPin, HIGH);
            String out = line;
            line = "";
            return out;
        }
        
        // Build line (skip \r)
        if (c != '\r') {
            line += char(c);
            
            // Safety: prevent buffer overflow
            if (line.length() > MAX_LINE) {
                line = "";
                digitalWrite(csPin, HIGH);
                return "";
            }
        }
    }
    
    digitalWrite(csPin, HIGH);
    return "";  // No complete line found in this read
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

float getLonLat(uint32_t deg_mag, bool N_E) {
  float decoded = decodeDeg(deg_mag);
  if (!N_E){
    return -decoded;
  }
  return decoded;
}


uint8_t getDir(String dir) {
  return (dir == "N" || dir == "E") ? 0 : 1;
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
    fix.lat_dir   = getDir(parts[3]);  // 0=N, 1=S

    // ----- Longitude -----
    float lon_deg = nmea_to_degrees(parts[4]);
    fix.lon_mag   = encodeDeg(lon_deg);
    fix.lon_dir   = getDir(parts[5]);  // 0=E, 1=W

    // ----- Altitude -----
    fix.altitude_m = (parts[9].length() > 0) ? parts[9].toInt() : 0;

    return fix;
}
