// gps_driver.h
#ifndef GPS_DRIVER_H
#define GPS_DRIVER_H
#include <Arduino.h>
#include <SPI.h>
struct GPSFix {
    bool     valid;
    bool     has_fix;
    uint32_t epoch_s;    // seconds since midnight UTC (or your own epoch)
    uint32_t lat_mag;    // scaled degrees * 1e4
    uint8_t  lat_dir;    // 0 = North, 1 = South
    uint32_t lon_mag;    // scaled degrees * 1e4
    uint8_t  lon_dir;    // 0 = East, 1 = West
    uint16_t altitude_m; // meters
};

// Read from a Stream (e.g., Serial1) until a full $GPGGA line is found.
// Returns true if a GPGGA sentence was captured into out_line.
String readNMEA(Stream &ser);
String readNMEA_SPI(SPIClass &spi, int csPin);
// Parse a $GPGGA sentence into a GPSFix.
// Returns true if parsing succeeded and fix is valid.

GPSFix parseGPSData(String parts[]);
bool valid_gps(const String &s);
void getParts(String out[], const String &gpgga);
bool hasFix(String parts[]);
float getLonLat(uint32_t deg_mag, bool N_E);
uint8_t getDir(String dir);


#endif // GPS_DRIVER_H
