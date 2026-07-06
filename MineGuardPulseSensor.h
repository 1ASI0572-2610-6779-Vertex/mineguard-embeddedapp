#ifndef MINEGUARD_PULSE_SENSOR_H
#define MINEGUARD_PULSE_SENSOR_H

/**
 * @file MineGuardPulseSensor.h
 * @brief Analog pulse sensor adapter with signal presence detection.
 *
 * Estimates BPM from waveform peaks and clears stale readings when the sensor
 * no longer receives a valid pulse signal.
 */

#include <Arduino.h>
#include <ModestIoT.h>

class MineGuardPulseSensor : public Sensor {
private:
    int beatsPerMinute;
    int rawSignalValue;
    int previousPublishedBpm;
    float baseline;
    int peak;
    int trough;
    bool waitingForFall;
    bool signalPresent;
    unsigned long lastAcceptedInterval;
    int consecutiveValidBeats;
    unsigned long lastBeatAt;
    unsigned long lastRefreshAt;

    void sampleSignal();
    void resetStaleReading(unsigned long now);

protected:
    void processEvent(Event& event) override;

public:
    static const int MINIMUM_SIGNAL_AMPLITUDE = 120;
    static const int MINIMUM_TRIGGER_DELTA = 60;
    static const int MINIMUM_BPM = 35;
    static const int MAXIMUM_BPM = 190;
    static const int REQUIRED_CONSECUTIVE_BEATS = 2;
    static const unsigned long MINIMUM_BEAT_INTERVAL_MS = 315;
    static const unsigned long MAXIMUM_BEAT_INTERVAL_MS = 1700;
    static const unsigned long STALE_READING_TIMEOUT_MS = 3000;
    static const unsigned long DISPLAY_REFRESH_INTERVAL_MS = 1000;

    MineGuardPulseSensor(int pin, EventHandler* parentHandler = nullptr);

    int getBeatsPerMinute() const;
    int getRawSignalValue() const;
    bool hasSignal() const;
};

#endif // MINEGUARD_PULSE_SENSOR_H
