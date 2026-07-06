#include "MineGuardCollisionSensor.h"

MineGuardCollisionSensor::MineGuardCollisionSensor(int pin, EventHandler* parentHandler)
    : Sensor(pin, parentHandler), collisionDetected(false), lastAcceptedAt(0) {
    pinMode(pin, INPUT_PULLUP);
    attachInterruptArg(pin, handleInterrupt, this, FALLING);
}

void IRAM_ATTR MineGuardCollisionSensor::handleInterrupt(void* argument) {
    MineGuardCollisionSensor* sensor = static_cast<MineGuardCollisionSensor*>(argument);
    if (sensor != nullptr) {
        sensor->collisionDetected = true;
    }
}

void MineGuardCollisionSensor::processEvent(Event& event) {
    if (event.identifier != MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER) {
        event.identifier = -1;
        return;
    }

    bool activeNow = digitalRead(pin) == LOW;
    if (!collisionDetected && !activeNow) {
        event.identifier = -1;
        return;
    }

    unsigned long now = millis();
    collisionDetected = false;
    if (now - lastAcceptedAt < COLLISION_DEBOUNCE_MS) {
        event.identifier = -1;
        return;
    }

    lastAcceptedAt = now;
    event = Event(COLLISION_DETECTED_EVENT_IDENTIFIER, pin);
}
