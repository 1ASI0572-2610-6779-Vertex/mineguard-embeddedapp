#include "MineGuardTelemetryPackage.h"

MineGuardTelemetryPackage::MineGuardTelemetryPackage(const char* deviceId, int bpm, float distanceCm,
                                                     bool collision, double latitude, double longitude,
                                                     bool locationAvailable)
    : deviceId(deviceId),
      bpm(bpm),
      distanceCm(distanceCm),
      collision(collision),
      latitude(latitude),
      longitude(longitude),
      locationAvailable(locationAvailable) {
}

void MineGuardTelemetryPackage::serialize(JsonDocument& serializationDestination) const {
    serializationDestination["device_id"] = deviceId;
    serializationDestination["bpm"] = bpm;
    serializationDestination["distance_cm"] = distanceCm;
    serializationDestination["collision"] = collision;

    if (locationAvailable) {
        serializationDestination["lat"] = latitude;
        serializationDestination["lng"] = longitude;
    }
}
