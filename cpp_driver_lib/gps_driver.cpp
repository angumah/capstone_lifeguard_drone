#include <Arduino.h>
#include <vector>

using namespace std;

bool isGPPGAInString(const String &s){
    return s.indexOf("GPGGA") != -1;
}


vector<String> splitGPPGA(const String &s, char delim=','){
    vector<String> parts;
    int start = 0;
    int end = s.indexOf(delim);

    while(end != -1) {
        parts.push_back(s.substring(start, end));
        start = end + 1;
        end = s.indexOf(delim, start);
    }
    parts.push_back(s.substring(start));
    return parts;
}


float convertToDecimalDegrees(const String &latorlong) {
    float degrees = latorlong.substring(0, latorlong.indexOf('.')).toFloat();
    float minutes = latorlong.substring(latorlong.indexOf('.') + 1).toFloat();

    float decimalDegrees = degrees + (minutes / 60.0);

    return decimalDegrees;

}

float convertDirection(float decimalDeg, char dir){
    float degDir = (dir == 'S' || dir == 'W') ? -decimalDeg : decimalDeg;
    return degDir;
}


vector<String> utmData(float latitude, float longitude){
    // Placeholder function for UTM conversion
    // In a real implementation, this would convert lat/long to UTM coordinates
    vector<String> utm;
    utm.push_back("UTM_Easting_Placeholder");
    utm.push_back("UTM_Northing_Placeholder");
    utm.push_back("UTM_Zone_Placeholder");
    return utm;

}
String UTCToEpoch(String &timeUTC){
    // timeUTC format: hhmmss.sss
    int hours = timeUTC.substring(0, 2).toInt();
    int minutes = timeUTC.substring(2, 4).toInt();
    int seconds = timeUTC.substring(4, 6).toInt();

    long totalSeconds = hours * 3600 + minutes * 60 + seconds;
    return String(totalSeconds);
}

void main(String &nmeaSentence){
    if(isGPPGAInString(nmeaSentence)){
        vector<String> gppgaParts = splitGPPGA(nmeaSentence);
        String timeUTC = gppgaParts[1];
        String latStr = gppgaParts[2];
        char latDir = gppgaParts[3].charAt(0);
        String lonStr = gppgaParts[4];
        char lonDir = gppgaParts[5].charAt(0);

        float latDecimal = convertToDecimalDegrees(latStr);
        float lonDecimal = convertToDecimalDegrees(lonStr);

        float latitude = convertDirection(latDecimal, latDir);
        float longitude = convertDirection(lonDecimal, lonDir);

        vector<String> utmCoordinates = utmData(latitude, longitude);
        String epochTime = UTCToEpoch(timeUTC);

        // Output results (for demonstration purposes)
        Serial.println("Latitude: " + String(latitude, 6));
        Serial.println("Longitude: " + String(longitude, 6));
        Serial.println("Epoch Time: " + epochTime);
        Serial.println("UTM Easting: " + utmCoordinates[0]);
        Serial.println("UTM Northing: " + utmCoordinates[1]);
        Serial.println("UTM Zone: " + utmCoordinates[2]);
    } else {
        Serial.println("No GPGGA data found.");
    }
}