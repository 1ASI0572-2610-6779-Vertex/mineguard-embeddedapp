#include "MineGuardEdgeGatewayClient.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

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
        Serial.print("Edge telemetry pending. WiFi status: ");
        Serial.println(WiFi.status());
        return false;
    }

    JsonDocument document;
    telemetryPackage.serialize(document);

    String payload;
    serializeJson(document, payload);

    Serial.print("Edge telemetry payload: ");
    Serial.println(payload);

    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    bool requestReady = http.begin(secureClient, telemetryEndpointUrl);
    if (!requestReady) {
        Serial.println("Edge telemetry rejected. HTTPS client could not start.");
        return false;
    }

    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-API-Key", apiKey);
    http.setTimeout(10000);

    int responseCode = http.POST(payload);
    if (responseCode < 200 || responseCode >= 300) {
        Serial.print("Edge telemetry rejected. HTTP ");
        Serial.print(responseCode);
        Serial.print(": ");
        Serial.println(http.getString());
    }
    http.end();

    if (responseCode >= 200 && responseCode < 300) {
        Serial.print("Edge telemetry accepted. HTTP ");
        Serial.println(responseCode);
    }

    return responseCode >= 200 && responseCode < 300;
}
