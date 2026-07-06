#ifndef MINEGUARD_BUZZER_H
#define MINEGUARD_BUZZER_H

/**
 * @file MineGuardBuzzer.h
 * @brief Passive buzzer actuator for MineGuard safety alarms.
 *
 * Uses a restrained tone for non-button danger states while keeping the class
 * name independent from framework-provided actuators.
 */

#include <ModestIoT.h>

class MineGuardBuzzer : public Actuator {
private:
    bool active;
    unsigned int frequency;

protected:
    void executeCommand(Command command) override;

public:
    static const int TURN_ON_COMMAND_IDENTIFIER = 300;
    static const int TURN_OFF_COMMAND_IDENTIFIER = 301;

    static const Command TURN_ON_COMMAND;
    static const Command TURN_OFF_COMMAND;

    MineGuardBuzzer(int pin, unsigned int frequency, CommandHandler* parentHandler = nullptr);

    bool isActive() const;
};

#endif // MINEGUARD_BUZZER_H
