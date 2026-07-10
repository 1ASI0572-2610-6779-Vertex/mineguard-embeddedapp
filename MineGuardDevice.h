#ifndef MINEGUARD_DEVICE_H
#define MINEGUARD_DEVICE_H

/**
 * @file MineGuardDevice.h
 * @brief MineGuard embedded device built on the Modest IoT Nano Framework.
 */

#include <Arduino.h>
#include <ModestIoT.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include "GPSSensor.h"
#include "MineGuardBuzzer.h"
#include "MineGuardCollisionSensor.h"
#include "MineGuardPulseSensor.h"
#include "MineGuardEdgeGatewayClient.h"
#include "SafetyPolicy.h"

class MineGuardDevice : public Device {
private:
    Led dangerLed;
    Led safeLed;
    MineGuardBuzzer buzzer;
    CharacterLcdDisplay display;

    UltrasonicSensor distanceSensor;
    MineGuardPulseSensor pulseSensor;
    MineGuardCollisionSensor collisionSensor;
    Button sosButton;
    GPSSensor gpsSensor;

    WiFiConnectivityDriver wifiDriver;
    MineGuardEdgeGatewayClient edgeGateway;
    SafetyPolicy safetyPolicy;
    TaskHandle_t pulseSamplingTaskHandle;
    SemaphoreHandle_t eventMutex;

    const char* deviceId;

    unsigned long collisionHoldUntil;
    unsigned long sosHoldUntil;
    unsigned long lastTelemetryQueuedAt;

    String lastDisplaySignature;
    bool lastDangerState;
    bool lastAlarmSoundState;
    bool indicatorsInitialized;

    void refreshIndicators(const MineGuardStatus& status);
    void refreshDisplay(const MineGuardStatus& status, int bpm, float distanceCm);
    void queueTelemetryIfDue(const MineGuardStatus& status, int bpm, float distanceCm);
    MineGuardStatus evaluateCurrentStatus();
    bool shouldSoundAlarm(const MineGuardStatus& status) const;
    String buildHeader(const MineGuardStatus& status) const;
    String buildDataLine(const MineGuardStatus& status, int bpm, float distanceCm) const;
    static void executePulseSamplingContext(void* taskParameters);

protected:
    void processQueuedTelemetryData(const TelemetryPackage* telemetryPackage) override;

public:
    static const int RED_LED_PIN = 15;
    static const int GREEN_LED_PIN = 2;
    static const int BUZZER_PIN = 23;
    static const uint8_t LCD_ADDRESS = 0x27;

    static const int DISTANCE_TRIG_PIN = 5;
    static const int DISTANCE_ECHO_PIN = 18;

    static const int PULSE_PIN = 32;
    static const int COLLISION_PIN = 4;
    static const int SOS_PIN = 19;
    static const int GPS_SERIAL = 2;
    static const int GPS_RX_PIN = 16;
    static const int GPS_TX_PIN = 17;

    static const unsigned long PULSE_SAMPLE_INTERVAL_MS = 10;
    static const unsigned long COLLISION_HOLD_MS = 3000;
    static const unsigned long SOS_HOLD_MS = 5000;
    static const unsigned long TELEMETRY_INTERVAL_MS = 5000;

    MineGuardDevice(const char* wifiSsid, const char* wifiPassword, const char* edgeTelemetryUrl,
                    const char* edgeDeviceId, const char* edgeApiKey);

    bool initialize();
    void on(Event event) override;
    ~MineGuardDevice() override;
};

#endif // MINEGUARD_DEVICE_H
