#pragma once
#include <Arduino.h>

template <uint8_t In1, uint8_t In2, uint8_t In3, uint8_t In4, int8_t DefaultDir = 1>
class Stepper28BYJ
{
private:
    int8_t _stepIndex = 0;

    // Writes the exact half-step coil configurations to the pins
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
        default: // Safe fallback: all coils off
            disable();
            break;
        }
    }

public:
    void begin()
    {
        pinMode(In1, OUTPUT);
        pinMode(In2, OUTPUT);
        pinMode(In3, OUTPUT);
        pinMode(In4, OUTPUT);
        disable(); // Start un-energized
    }

    // Turns off all output paths to prevent the ULN2003A from draining battery / overheating
    void disable()
    {
        digitalWrite(In1, LOW);
        digitalWrite(In2, LOW);
        digitalWrite(In3, LOW);
        digitalWrite(In4, LOW);
    }

    // Increments a single step in a given direction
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
    }
};
