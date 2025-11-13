import utm
import serial
from datetime import datetime, timezone

def isGPPAInString(s):
    return 'GPGGA' in s


def getDetails(s):
    return s.split(',')


def degMinstoDegDec(latOrLong):
    deg = float(latOrLong[:-7])
    mins = float(latOrLong[-7:])
    return deg + (mins / 60)


def convertDirection(deg, dir):
    return deg * -1 if dir in ['W', 'S'] else deg


def convertToUTM(lat, lon):
    UTMVals = utm.from_latlon(lat, lon)
    return [UTMVals[0], UTMVals[1], UTMVals[2], UTMVals[3]]


def convertUTCToEpoch(timeUTC):
    date = datetime.now(timezone.utc).date()
    hours = int(timeUTC[0:2])
    minutes = int(timeUTC[2:4])
    seconds = float(timeUTC[4:])
    dt = datetime(
        date.year, date.month, date.day,
        hours, minutes, int(seconds),
        int((seconds % 1) * 1e6),
        tzinfo=timezone.utc
    )
    return dt.timestamp()


def main(gpggaRead):
    if isGPPAInString(gpggaRead):
        metrics = getDetails(gpggaRead)[1:]
        UTC = metrics[0]
        Latitude = metrics[1]
        LatitudeDir = metrics[2]
        Longitude = metrics[3]
        LongitudeDir = metrics[4]
        HDOP = metrics[7]
        altitude = metrics[8]

        latDec = convertDirection(degMinstoDegDec(Latitude), LatitudeDir)
        lonDec = convertDirection(degMinstoDegDec(Longitude), LongitudeDir)

        UTMData = convertToUTM(latDec, lonDec)
        epochTime = convertUTCToEpoch(UTC)
