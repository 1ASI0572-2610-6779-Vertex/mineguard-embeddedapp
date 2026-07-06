#ifndef MINEGUARD_COLLISION_SENSOR_H
#define MINEGUARD_COLLISION_SENSOR_H

/**
 * @file MineGuardCollisionSensor.h
 * @brief Interrupt-driven collision sensor for the MineGuard embedded device.
 *
 * Captures short active-low impact pulses that can be missed by debounced
 * button polling.
 */

#include <Arduino.h>
#include <ModestIoT.h>

class MineGuardCollisionSensor : public Sensor {
private:
    volatile bool collisionDetected;
    unsigned long lastAcceptedAt;

    static void IRAM_ATTR handleInterrupt(void* argument);

protected:
    void processEvent(Event& event) override;

public:
    static const int COLLISION_DETECTED_EVENT_IDENTIFIER = 410;
    static const unsigned long COLLISION_DEBOUNCE_MS = 80;

    MineGuardCollisionSensor(int pin, EventHandler* parentHandler = nullptr);
};

#endif // MINEGUARD_COLLISION_SENSOR_H
