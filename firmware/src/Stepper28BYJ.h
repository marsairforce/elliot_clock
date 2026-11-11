#pragma once
#include <Arduino.h>

const int MOTOR_DELAY = 4; // in milliseconds
constexpr unsigned long PAUSE_US = (60UL * 1000UL * 1000UL) / 4096UL;
constexpr unsigned long FAST_PAUSE_US = 1000UL;
// this used to be 4000
constexpr unsigned long MOTOR_STEP_PAUSE_US = 2000UL;

constexpr int STEPS_PER_REVOLUTION = 4096; // 28BYJ-48 stepper motor with 1:64 gear reduction and 64 half-steps per revolution
// Tracking Time via Motor Steps
// 4096 steps per minute = ~68.2667 steps per second
constexpr float STEPS_PER_SECOND = STEPS_PER_REVOLUTION / 60.0f;
template <uint8_t In1, uint8_t In2, uint8_t In3, uint8_t In4, int8_t DefaultDir = 1>
class Stepper28BYJ
{
private:
    int8_t _stepIndex = 0;
    unsigned long _lastStepTimeMs = 0;
    bool _isCurrentlyEnabled = false;

    // Time in milliseconds to leave the coils energized after a step completes
    // This used to be 15ms
    static constexpr unsigned long HOLD_DURATION_MS = 10;

    void writePhase(uint8_t index)
    {
        switch (index)
        {
        case 0: // Coil 1 Only
            digitalWrite(In1, HIGH);
            digitalWrite(In2, LOW);
            digitalWrite(In3, LOW);
            digitalWrite(In4, LOW);
            break;
        case 1: // Coils 1 & 2
            digitalWrite(In1, HIGH);
            digitalWrite(In2, HIGH);
            digitalWrite(In3, LOW);
            digitalWrite(In4, LOW);
            break;
        case 2: // Coil 2 Only
            digitalWrite(In1, LOW);
            digitalWrite(In2, HIGH);
            digitalWrite(In3, LOW);
            digitalWrite(In4, LOW);
            break;
        case 3: // Coils 2 & 3
            digitalWrite(In1, LOW);
            digitalWrite(In2, HIGH);
            digitalWrite(In3, HIGH);
            digitalWrite(In4, LOW);
            break;
        case 4: // Coil 3 Only
            digitalWrite(In1, LOW);
            digitalWrite(In2, LOW);
            digitalWrite(In3, HIGH);
            digitalWrite(In4, LOW);
            break;
        case 5: // Coils 3 & 4
            digitalWrite(In1, LOW);
            digitalWrite(In2, LOW);
            digitalWrite(In3, HIGH);
            digitalWrite(In4, HIGH);
            break;
        case 6: // Coil 4 Only
            digitalWrite(In1, LOW);
            digitalWrite(In2, LOW);
            digitalWrite(In3, LOW);
            digitalWrite(In4, HIGH);
            break;
        case 7: // Coils 4 & 1
            digitalWrite(In1, HIGH);
            digitalWrite(In2, LOW);
            digitalWrite(In3, LOW);
            digitalWrite(In4, HIGH);
            break;
        default:
            disable();
            break;
        }
        _isCurrentlyEnabled = true;
    }

public:
    void begin()
    {
        pinMode(In1, OUTPUT);
        pinMode(In2, OUTPUT);
        pinMode(In3, OUTPUT);
        pinMode(In4, OUTPUT);
        disable();
    }

    void disable()
    {
        digitalWrite(In1, LOW);
        digitalWrite(In2, LOW);
        digitalWrite(In3, LOW);
        digitalWrite(In4, LOW);
        _isCurrentlyEnabled = false;
    }

    // Increments a single step and records the execution time
    void step(int8_t dir = DefaultDir)
    {
        if (dir > 0)
        {
            _stepIndex = (_stepIndex + 1) % 8;
        }
        else if (dir < 0)
        {
            _stepIndex = (_stepIndex - 1 + 8) % 8;
        }
        writePhase(_stepIndex);
        _lastStepTimeMs = millis(); // Refresh power-down countdown anchor
    }

    // NEW: Non-blocking manager function. Must be called continuously in loop()
    void update()
    {
        if (_isCurrentlyEnabled && (millis() - _lastStepTimeMs >= HOLD_DURATION_MS))
        {
            disable(); // Safely shut down driver paths during clock idle periods
        }
    }
};
