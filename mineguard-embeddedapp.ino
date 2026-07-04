/**
 * @file mineguard-embeddedapp.ino
 * @brief MineGuard embedded application using Modest IoT Nano Framework.
 */

#include <Arduino.h>
#include <ModestIoT.h>
#include <Wire.h>
#include "MineGuardDevice.h"

static const char* WIFI_SSID = "";
static const char* WIFI_PASSWORD = "";

// Use the IP address of the computer or gateway running the Flask edge service.
// Do not use localhost or 127.0.0.1 from the ESP32.
static const char* EDGE_TELEMETRY_URL = "http://192.168.1.100:5001/api/v1/telemetry";
static const char* EDGE_DEVICE_ID = "smart-band-001";
static const char* EDGE_API_KEY = "test-api-key-123";

MineGuardDevice* device = nullptr;

void setup() {
    Serial.begin(115200);
    Wire.begin(21, 22); // I2C: SDA=21, SCL=22

    Serial.println("MineGuard embedded application starting...");
    device = new MineGuardDevice(
        WIFI_SSID,
        WIFI_PASSWORD,
        EDGE_TELEMETRY_URL,
        EDGE_DEVICE_ID,
        EDGE_API_KEY
    );
    device->initialize();
}

void loop() {
    // Runtime work is handled by the Modest IoT framework tasks and scheduler.
    vTaskDelay(pdMS_TO_TICKS(60000));
}
