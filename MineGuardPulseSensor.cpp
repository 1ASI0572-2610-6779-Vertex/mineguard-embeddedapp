#include "MineGuardPulseSensor.h"

MineGuardPulseSensor::MineGuardPulseSensor(int pin, EventHandler* parentHandler)
    : Sensor(pin, parentHandler),
      beatsPerMinute(0),
      rawSignalValue(0),
      previousPublishedBpm(-1),
      baseline(0.0f),
      peak(0),
      trough(4095),
      waitingForFall(false),
      signalPresent(false),
      lastAcceptedInterval(0),
      consecutiveValidBeats(0),
      lastBeatAt(0),
      lastRefreshAt(0) {
    analogReadResolution(12);
#if defined(ARDUINO_ARCH_ESP32)
    analogSetPinAttenuation(pin, ADC_11db);
#endif
    pinMode(pin, INPUT);
}

void MineGuardPulseSensor::sampleSignal() {
    rawSignalValue = analogRead(pin);

    if (baseline <= 0.0f) {
        baseline = rawSignalValue;
        peak = rawSignalValue;
        trough = rawSignalValue;
        return;
    }

    baseline = (baseline * 0.95f) + (rawSignalValue * 0.05f);
    if (rawSignalValue > peak) {
        peak = rawSignalValue;
    }
    if (rawSignalValue < trough) {
        trough = rawSignalValue;
    }
}

void MineGuardPulseSensor::resetStaleReading(unsigned long now) {
    if (lastBeatAt == 0 || now - lastBeatAt <= STALE_READING_TIMEOUT_MS) {
        return;
    }

    beatsPerMinute = 0;
    signalPresent = false;
    waitingForFall = false;
    lastAcceptedInterval = 0;
    consecutiveValidBeats = 0;
    peak = rawSignalValue;
    trough = rawSignalValue;
    lastBeatAt = 0;
}

void MineGuardPulseSensor::processEvent(Event& event) {
    if (event.identifier != MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER) {
        event.identifier = -1;
        return;
    }

    unsigned long now = millis();
    int previousBpm = beatsPerMinute;

    sampleSignal();

    int amplitude = peak - trough;
    signalPresent = amplitude >= MINIMUM_SIGNAL_AMPLITUDE;
    int triggerLevel = static_cast<int>(baseline) + max(MINIMUM_TRIGGER_DELTA, amplitude / 3);

    if (signalPresent && !waitingForFall && rawSignalValue > triggerLevel) {
        unsigned long interval = now - lastBeatAt;
        if (lastBeatAt > 0 && interval >= MINIMUM_BEAT_INTERVAL_MS && interval <= MAXIMUM_BEAT_INTERVAL_MS) {
            int candidateBpm = 60000 / interval;
            if (candidateBpm >= MINIMUM_BPM && candidateBpm <= MAXIMUM_BPM) {
                bool intervalIsStable = lastAcceptedInterval == 0 ||
                                        abs((long)interval - (long)lastAcceptedInterval) <= (long)(lastAcceptedInterval / 3);
                if (intervalIsStable) {
                    consecutiveValidBeats++;
                } else {
                    consecutiveValidBeats = 1;
                }

                lastAcceptedInterval = interval;
                if (consecutiveValidBeats >= REQUIRED_CONSECUTIVE_BEATS) {
                    beatsPerMinute = candidateBpm;
                }
            }
        }
        lastBeatAt = now;
        waitingForFall = true;
    }

    if (waitingForFall && rawSignalValue < baseline) {
        waitingForFall = false;
        peak = rawSignalValue;
        trough = rawSignalValue;
    }

    resetStaleReading(now);

    bool bpmChanged = beatsPerMinute != previousBpm || beatsPerMinute != previousPublishedBpm;
    bool refreshDue = now - lastRefreshAt >= DISPLAY_REFRESH_INTERVAL_MS;
    if (bpmChanged || refreshDue) {
        previousPublishedBpm = beatsPerMinute;
        lastRefreshAt = now;
        event = Event(DATA_READ_EVENT_IDENTIFIER, pin);
        return;
    }

    event.identifier = -1;
}

int MineGuardPulseSensor::getBeatsPerMinute() const {
    return beatsPerMinute;
}

int MineGuardPulseSensor::getRawSignalValue() const {
    return rawSignalValue;
}

bool MineGuardPulseSensor::hasSignal() const {
    return signalPresent && beatsPerMinute > 0;
}
