#ifndef MINEGUARD_TELEMETRY_PACKAGE_H
#define MINEGUARD_TELEMETRY_PACKAGE_H

/**
 * @file MineGuardTelemetryPackage.h
 * @brief Telemetry payload sent by the MineGuard embedded device.
 */

#include <ModestIoT.h>

class MineGuardTelemetryPackage : public TelemetryPackage {
private:
    const char* deviceId;
    int bpm;
    float distanceCm;
    bool collision;
    double latitude;
    double longitude;
    bool locationAvailable;

public:
    MineGuardTelemetryPackage(const char* deviceId, int bpm, float distanceCm, bool collision,
                              double latitude, double longitude, bool locationAvailable);

    void serialize(JsonDocument& serializationDestination) const override;
};

#endif // MINEGUARD_TELEMETRY_PACKAGE_H
