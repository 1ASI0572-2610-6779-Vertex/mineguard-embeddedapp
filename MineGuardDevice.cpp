#include "MineGuardDevice.h"
#include "MineGuardTelemetryPackage.h"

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
      collisionButton(COLLISION_PIN, 80, this),
      sosButton(SOS_PIN, 80, this),
      gpsSensor(GPS_SERIAL, GPS_RX_PIN, GPS_TX_PIN, this),
      wifiDriver(wifiSsid, wifiPassword),
      edgeGateway(wifiDriver, edgeTelemetryUrl, edgeApiKey),
      deviceId(edgeDeviceId),
      collisionHoldUntil(0),
      sosHoldUntil(0),
      lastTelemetryQueuedAt(0),
      lastDisplaySignature(""),
      lastDangerState(false),
      indicatorsInitialized(false) {
}

bool MineGuardDevice::initialize() {
    Serial.println("Initializing MineGuard with Modest IoT Nano Framework...");

    wifiDriver.connect();
    initializeAsynchronousEngine(10);

    appendSensorToScheduler(&distanceSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&pulseSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&collisionButton, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&sosButton, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
    appendSensorToScheduler(&gpsSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);

    display.setLineBuffer(0, " MineGuard Ready");
    display.setLineBuffer(1, "Framework active");
    display.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);

    refreshIndicators(false);
    Serial.println("MineGuard ready. Framework scheduler is active.");
    return true;
}

void MineGuardDevice::on(Event event) {
    if (event.identifier == Button::BUTTON_PRESSED_EVENT_IDENTIFIER) {
        if (event.sourceId == COLLISION_PIN) {
            Serial.println(">> EVENT: COLLISION DETECTED");
            collisionHoldUntil = millis() + COLLISION_HOLD_MS;
        } else if (event.sourceId == SOS_PIN) {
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

    if (status.danger != lastDangerState || !indicatorsInitialized) {
        refreshIndicators(status.danger);
        lastDangerState = status.danger;
        indicatorsInitialized = true;
    }

    refreshDisplay(status, bpm, distanceCm);
    queueTelemetryIfDue(status, bpm, distanceCm);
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
        bpm > 0,
        millis() < collisionHoldUntil,
        millis() < sosHoldUntil
    };
    return safetyPolicy.evaluate(snapshot);
}

void MineGuardDevice::refreshIndicators(bool danger) {
    if (danger) {
        dangerLed.handle(Led::TURN_ON_COMMAND);
        safeLed.handle(Led::TURN_OFF_COMMAND);
        buzzer.handle(Buzzer::TURN_ON_COMMAND);
    } else {
        dangerLed.handle(Led::TURN_OFF_COMMAND);
        safeLed.handle(Led::TURN_ON_COMMAND);
        buzzer.handle(Buzzer::TURN_OFF_COMMAND);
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

    bool sent = edgeGateway.sendTelemetryRecord(*telemetryPackage);
    Serial.println(sent ? "Edge telemetry sent." : "Edge telemetry pending.");
}
