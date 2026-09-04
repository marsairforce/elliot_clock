#pragma once
#include <Arduino.h>
class PiezoBuzzer
{
private:
    uint8_t _pin;

public:
    PiezoBuzzer(uint8_t pin) { _pin = pin; }

    void begin()
    {
        pinMode(_pin, OUTPUT);
    }

    void play(unsigned int frequency)
    {
        tone(_pin, frequency);
    }
    // Low, alternating double-beep warning
    void errorSound()
    {
        tone(_pin, 150, 150);
        delay(200);
        tone(_pin, 150, 150);
        delay(150);
    }

    // Very quick, crisp tactile feedback chirp
    void clickSound()
    {
        tone(_pin, 3000, 10); // High pitch, ultra short duration
    }

    void tickSound()
    {
        tone(PIN_BUZZER, 900, 15);
    }
    void playHourlyChime()
    {
        tone(PIN_BUZZER, 1500);
        delay(150);
        tone(PIN_BUZZER, 1200);
        delay(300);
        noTone(PIN_BUZZER);
    }

    void play(unsigned int frequency, unsigned long duration)
    {
        tone(_pin, frequency, duration);
    }
    void stop()
    {
        noTone(_pin);
    }
};
