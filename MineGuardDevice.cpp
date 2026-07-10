#include "MineGuardDevice.h"
#include "MineGuardTelemetryPackage.h"
#include <WiFi.h>

MineGuardDevice::MineGuardDevice(const char* wifiSsid, const char* wifiPassword,
                                 const char* edgeTelemetryUrl, const char* edgeDeviceId,
                                 const char* edgeApiKey)
    : Device(100, 0),
      dangerLed(RED_LED_PIN, false, this),
      safeLed(GREEN_LED_PIN, true, this),
      buzzer(BUZZER_PIN, 450, this),
      display(LCD_ADDRESS, 16, 2, true, this),
      distanceSensor(DISTANCE_TRIG_PIN, DISTANCE_ECHO_PIN, this),
      pulseSensor(PULSE_PIN, this),
      collisionSensor(COLLISION_PIN, this),
      sosButton(SOS_PIN, 80, this),
      gpsSensor(GPS_SERIAL, GPS_RX_PIN, GPS_TX_PIN, this),
      wifiDriver(wifiSsid, wifiPassword),
      edgeGateway(wifiDriver, edgeTelemetryUrl, edgeApiKey),
      pulseSamplingTaskHandle(nullptr),
      eventMutex(nullptr),
      deviceId(edgeDeviceId),
      collisionHoldUntil(0),
      sosHoldUntil(0),
      lastTelemetryQueuedAt(0),
      lastDisplaySignature(""),
      lastDangerState(false),
      lastAlarmSoundState(false),
      indicatorsInitialized(false) {
}

MineGuardDevice::~MineGuardDevice() {
    if (pulseSamplingTaskHandle != nullptr) {
        vTaskDelete(pulseSamplingTaskHandle);
        pulseSamplingTaskHandle = nullptr;
    }

    if (eventMutex != nullptr) {
        vSemaphoreDelete(eventMutex);
        eventMutex = nullptr;
    }
}

bool MineGuardDevice::initialize() {
    Serial.println("Initializing MineGuard with Modest IoT Nano Framework...");

    eventMutex = xSemaphoreCreateMutex();
    if (eventMutex == nullptr) {
        Serial.println("MineGuard initialization failed: event mutex unavailable.");
        return false;
    }

    wifiDriver.connect();
    Serial.println("WiFi connection requested. Use a 2.4 GHz network for ESP32.");
    initializeAsynchronousEngine(10);

    appendSensorToScheduler(&distanceSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&collisionSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&sosButton, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&gpsSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);

    display.setLineBuffer(0, " MineGuard Ready");
    display.setLineBuffer(1, "Framework active");
    display.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);

    MineGuardSnapshot initialSnapshot = {999.0f, 0, false, false, false};
    MineGuardStatus initialStatus = safetyPolicy.evaluate(initialSnapshot);
    refreshIndicators(initialStatus);

    const BaseType_t pulseTaskCreated = xTaskCreatePinnedToCore(
        &MineGuardDevice::executePulseSamplingContext,
        "PulseSampler",
        3072,
        this,
        2,
        &pulseSamplingTaskHandle,
        0);
    if (pulseTaskCreated != pdPASS) {
        Serial.println("MineGuard initialization failed: pulse sampler unavailable.");
        return false;
    }

    Serial.println("MineGuard ready. Framework scheduler is active.");
    return true;
}

void MineGuardDevice::on(Event event) {
    bool lockTaken = false;
    if (eventMutex != nullptr) {
        if (xSemaphoreTake(eventMutex, portMAX_DELAY) != pdTRUE) {
            return;
        }
        lockTaken = true;
    }

    if (event.identifier == MineGuardCollisionSensor::COLLISION_DETECTED_EVENT_IDENTIFIER) {
        Serial.println(">> EVENT: COLLISION DETECTED");
        collisionHoldUntil = millis() + COLLISION_HOLD_MS;
    } else if (event.identifier == Button::BUTTON_PRESSED_EVENT_IDENTIFIER) {
        if (event.sourceId == SOS_PIN) {
            Serial.println(">> EVENT: SOS PRESSED");
            sosHoldUntil = millis() + SOS_HOLD_MS;
        }
    }

    MineGuardStatus status = evaluateCurrentStatus();
    int bpm = pulseSensor.getBeatsPerMinute();
    float distanceCm = distanceSensor.getDistanceInCentimeters();
    if (distanceCm < 0.0f) {
        distanceCm = 999.0f;
    }

    bool alarmSound = shouldSoundAlarm(status);
    if (status.danger != lastDangerState || alarmSound != lastAlarmSoundState || !indicatorsInitialized) {
        refreshIndicators(status);
        lastDangerState = status.danger;
        lastAlarmSoundState = alarmSound;
        indicatorsInitialized = true;
    }

    refreshDisplay(status, bpm, distanceCm);
    queueTelemetryIfDue(status, bpm, distanceCm);

    if (lockTaken) {
        xSemaphoreGive(eventMutex);
    }
}

void MineGuardDevice::executePulseSamplingContext(void* taskParameters) {
    MineGuardDevice* device = static_cast<MineGuardDevice*>(taskParameters);
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        device->pulseSensor.on(Event(Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER));
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(PULSE_SAMPLE_INTERVAL_MS));
    }
}

MineGuardStatus MineGuardDevice::evaluateCurrentStatus() {
    int bpm = pulseSensor.getBeatsPerMinute();
    float distanceCm = distanceSensor.getDistanceInCentimeters();
    if (distanceCm < 0.0f) {
        distanceCm = 999.0f;
    }

    MineGuardSnapshot snapshot = {
        distanceCm,
        bpm,
        pulseSensor.hasSignal(),
        millis() < collisionHoldUntil,
        millis() < sosHoldUntil
    };
    return safetyPolicy.evaluate(snapshot);
}

bool MineGuardDevice::shouldSoundAlarm(const MineGuardStatus& status) const {
    return status.proximityAlert ||
           status.highHeartRateAlert ||
           status.fatigueAlert ||
           status.collisionAlert;
}

void MineGuardDevice::refreshIndicators(const MineGuardStatus& status) {
    if (status.danger) {
        dangerLed.handle(Led::TURN_ON_COMMAND);
        safeLed.handle(Led::TURN_OFF_COMMAND);
    } else {
        dangerLed.handle(Led::TURN_OFF_COMMAND);
        safeLed.handle(Led::TURN_ON_COMMAND);
    }

    if (shouldSoundAlarm(status)) {
        buzzer.handle(MineGuardBuzzer::TURN_ON_COMMAND);
    } else {
        buzzer.handle(MineGuardBuzzer::TURN_OFF_COMMAND);
    }
}

String MineGuardDevice::buildHeader(const MineGuardStatus& status) const {
    char header[17];
    if (status.sosAlert) {
        snprintf(header, sizeof(header), "!SOS ACTIVATED! ");
    } else if (status.collisionAlert) {
        snprintf(header, sizeof(header), "!COLLISION ALERT");
    } else if (status.proximityAlert) {
        snprintf(header, sizeof(header), "!NEAR OBJECT!  ");
    } else if (status.highHeartRateAlert) {
        snprintf(header, sizeof(header), "!HIGH HEART RATE");
    } else if (status.fatigueAlert) {
        snprintf(header, sizeof(header), "!FATIGUE ALERT! ");
    } else {
        snprintf(header, sizeof(header), "MineGuard [OK]  ");
    }
    return String(header);
}

String MineGuardDevice::buildDataLine(const MineGuardStatus& status, int bpm, float distanceCm) const {
    char buffer[17];
    if (status.sosAlert) {
        if (gpsSensor.hasFix()) {
            snprintf(buffer, sizeof(buffer), "G:%2.2f,%2.2f", gpsSensor.getLatitude(), gpsSensor.getLongitude());
        } else {
            snprintf(buffer, sizeof(buffer), "GPS: Searching..");
        }
    } else if (bpm > 0) {
        snprintf(buffer, sizeof(buffer), "D:%3dcm P:%3dbpm", (int)distanceCm, bpm);
    } else {
        snprintf(buffer, sizeof(buffer), "D:%3dcm P:--- ", (int)distanceCm);
    }
    return String(buffer);
}

void MineGuardDevice::refreshDisplay(const MineGuardStatus& status, int bpm, float distanceCm) {
    String header = buildHeader(status);
    String dataLine = buildDataLine(status, bpm, distanceCm);
    String signature = header + "|" + dataLine + (status.danger ? "|D" : "|S");

    if (signature == lastDisplaySignature) {
        return;
    }

    display.setLineBuffer(0, header.c_str());
    display.setLineBuffer(1, dataLine.c_str());
    display.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);
    lastDisplaySignature = signature;

    Serial.print("[CHANGE] ");
    Serial.print(header);
    Serial.print(" | ");
    Serial.println(dataLine);
}

void MineGuardDevice::queueTelemetryIfDue(const MineGuardStatus& status, int bpm, float distanceCm) {
    if (millis() - lastTelemetryQueuedAt < TELEMETRY_INTERVAL_MS) {
        return;
    }

    TelemetryPackage* telemetryPackage = new MineGuardTelemetryPackage(
        deviceId,
        bpm,
        distanceCm,
        status.collisionAlert,
        gpsSensor.getLatitude(),
        gpsSensor.getLongitude(),
        gpsSensor.hasFix()
    );

    if (enqueueTelemetryPayload(&telemetryPackage)) {
        lastTelemetryQueuedAt = millis();
    } else {
        delete telemetryPackage;
    }
}

void MineGuardDevice::processQueuedTelemetryData(const TelemetryPackage* telemetryPackage) {
    if (telemetryPackage == nullptr) {
        return;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("WiFi connected. IP: ");
        Serial.println(WiFi.localIP());
    }

    bool sent = edgeGateway.sendTelemetryRecord(*telemetryPackage);
    Serial.println(sent ? "Edge telemetry sent." : "Edge telemetry pending.");
}
