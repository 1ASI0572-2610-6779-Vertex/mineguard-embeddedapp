#include "GPSSensor.h"
#include <Arduino.h>

GPSSensor::GPSSensor(int uartNum, int rx, int tx, EventHandler* parentHandler)
    : Sensor(uartNum, parentHandler),
      gpsSerial(uartNum),
      latitude(0.0),
      longitude(0.0),
      rxPin(rx),
      txPin(tx),
      locationFix(false) {
    gpsSerial.begin(9600, SERIAL_8N1, rxPin, txPin);
    Serial.println("GPS initialized!");
}

void GPSSensor::processEvent(Event& event) {
    if (event.identifier != MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER) {
        event.identifier = -1;
        return;
    }

    bool hadFix = locationFix;
    double previousLatitude = latitude;
    double previousLongitude = longitude;

    scanLocation();

    if (locationFix && (!hadFix || latitude != previousLatitude || longitude != previousLongitude)) {
        event = Event(DATA_READ_EVENT_IDENTIFIER, pin);
        return;
    }

    event.identifier = -1;
}

void GPSSensor::scanLocation() {
    while (gpsSerial.available()) {
        gps.encode(gpsSerial.read());
    }

    if (gps.location.isValid()) {
        latitude = gps.location.lat();
        longitude = gps.location.lng();
        locationFix = true;
    }
}

double GPSSensor::getLatitude() const {
    return latitude;
}

double GPSSensor::getLongitude() const {
    return longitude;
}

bool GPSSensor::hasFix() const {
    return locationFix;
}
