#pragma once
#include <Arduino.h>
class PiezoBuzzer
{
private:
    uint8_t _pin;

    bool _enabled;

public:
    PiezoBuzzer(uint8_t pin)
    {
        _pin = pin;
        _enabled = true;
    }

    void begin()
    {
        pinMode(_pin, OUTPUT);
    }

    void play(unsigned int frequency)
    {
        if (!_enabled)
        {
            return;
        }
        tone(_pin, frequency);
    }
    // Low, alternating double-beep warning
    void errorSound()
    {
        if (!_enabled)
        {
            return;
        }
        tone(_pin, 150, 150);
        delay(200);
        tone(_pin, 150, 150);
        delay(150);
    }

    // Very quick, crisp tactile feedback chirp
    void clickSound()
    {
        if (!_enabled)
        {
            return;
        }
        tone(_pin, 3000, 10); // High pitch, ultra short duration
    }

    void clockTick(uint8_t currentSecond)
    {
        if (!_enabled)
            return;

        if (currentSecond % 2 == 0)
        {
            tone(_pin, 2100, 3); // Sweeter, lower "Tick"
        }
        else
        {
            tone(_pin, 2600, 4); // Clear "Tock"
        }
    }

    void playHourlyChime()
    {
        if (!_enabled)
        {
            return;
        }
        tone(PIN_BUZZER, 1500);
        delay(150);
        tone(PIN_BUZZER, 1200);
        delay(300);
        noTone(PIN_BUZZER);
    }

    void play(unsigned int frequency, unsigned long duration)
    {
        if (!_enabled)
        {
            return;
        }
        tone(_pin, frequency, duration);
    }
    void stop()
    {
        noTone(_pin);
    }

    void setEnabled(bool _t) { _enabled = _t; }

    bool isEnabled() const
    {
        return _enabled;
    }

    void toggleEnabled()
    {
        _enabled = !_enabled;
    }
};
