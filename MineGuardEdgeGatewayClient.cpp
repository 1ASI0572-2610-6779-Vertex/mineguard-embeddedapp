#include "MineGuardEdgeGatewayClient.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>

MineGuardEdgeGatewayClient::MineGuardEdgeGatewayClient(ConnectivityDriver& connectivityDriver,
                                                       const char* telemetryEndpointUrl,
                                                       const char* apiKey)
    : connectivityDriver(connectivityDriver),
      telemetryEndpointUrl(telemetryEndpointUrl),
      apiKey(apiKey) {
}

bool MineGuardEdgeGatewayClient::sendTelemetryRecord(const TelemetryPackage& telemetryPackage) {
    if (!connectivityDriver.canTransmit()) {
        connectivityDriver.connect();
        return false;
    }

    JsonDocument document;
    telemetryPackage.serialize(document);

    String payload;
    serializeJson(document, payload);

    HTTPClient http;
    http.begin(telemetryEndpointUrl);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-API-Key", apiKey);

    int responseCode = http.POST(payload);
    if (responseCode < 200 || responseCode >= 300) {
        Serial.print("Edge telemetry rejected. HTTP ");
        Serial.print(responseCode);
        Serial.print(": ");
        Serial.println(http.getString());
    }
    http.end();

    return responseCode >= 200 && responseCode < 300;
}
