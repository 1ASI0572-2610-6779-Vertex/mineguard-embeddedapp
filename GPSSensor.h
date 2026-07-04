#ifndef GPS_SENSOR_H
#define GPS_SENSOR_H

#include <ModestIoT.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

class GPSSensor : public Sensor {
private:
    TinyGPSPlus gps;
    HardwareSerial gpsSerial;
    double latitude;
    double longitude;
    int rxPin;
    int txPin;
    bool locationFix;

protected:
    void processEvent(Event& event) override;

public:
    GPSSensor(int uartNum, int rx, int tx, EventHandler* parentHandler = nullptr);

    void scanLocation();
    double getLatitude() const;
    double getLongitude() const;
    bool hasFix() const;
};

#endif //GPS_SENSOR_H
