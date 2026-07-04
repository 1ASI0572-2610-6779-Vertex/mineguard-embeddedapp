#ifndef BUZZER_H
#define BUZZER_H

/**
 * @file Buzzer.h
 * @brief Passive buzzer actuator for the MineGuard embedded application.
 *
 * Framework actuator that drives a passive piezo buzzer with a restrained
 * alarm tone.
 */

#include <ModestIoT.h>

class Buzzer : public Actuator {
private:
    bool active;            ///< Current buzzer state.
    unsigned int frequency; ///< Alarm tone frequency in Hz.

protected:
    void executeCommand(Command command) override;

public:
    static const int TURN_ON_COMMAND_IDENTIFIER = 300;
    static const int TURN_OFF_COMMAND_IDENTIFIER = 301;

    static const Command TURN_ON_COMMAND;
    static const Command TURN_OFF_COMMAND;

    /**
     * @brief Constructs the buzzer actuator.
     * @param pin Output GPIO pin connected to the buzzer.
     * @param frequency Alarm tone frequency in Hz (default: 1000).
     * @param parentHandler Optional parent command handler.
     */
    Buzzer(int pin, unsigned int frequency = 1000, CommandHandler* parentHandler = nullptr);

    /** @brief Returns whether the buzzer is currently sounding. */
    bool isActive() const;
};

#endif // BUZZER_H
