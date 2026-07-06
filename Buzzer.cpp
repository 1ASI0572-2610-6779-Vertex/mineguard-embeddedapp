#include "Buzzer.h"
#include <Arduino.h>

const Command Buzzer::TURN_ON_COMMAND = Command(Buzzer::TURN_ON_COMMAND_IDENTIFIER);
const Command Buzzer::TURN_OFF_COMMAND = Command(Buzzer::TURN_OFF_COMMAND_IDENTIFIER);

Buzzer::Buzzer(int pin, unsigned int frequency, CommandHandler* parentHandler)
    : Actuator(pin, parentHandler), active(false), frequency(frequency) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}

void Buzzer::executeCommand(Command command) {
    if (command == TURN_ON_COMMAND) {
        tone(pin, frequency);
        active = true;
    } else if (command == TURN_OFF_COMMAND) {
        noTone(pin);
        active = false;
    }
}

bool Buzzer::isActive() const {
    return active;
}
