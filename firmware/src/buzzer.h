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

    uint8_t clockTick(uint8_t currentSecond)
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
        return currentSecond;
    }

    void playHourlyChime(int hour12)
    {
        if (!_enabled)
        {
            return;
        }
        // Authentic 16-note Westminster Quarters full-hour melody
        // Based on Wikipedia changes 2, 3, 4, and 5 (B3, E4, F#4, G#4)
        int westminsterNotes[16] = {
            330, 415, 370, 247, // Change 2: E4, G#4, F#4, B3
            330, 370, 415, 330, // Change 3: E4, F#4, G#4, E4
            415, 330, 370, 247, // Change 4: G#4, E4, F#4, B3
            247, 370, 415, 330  // Change 5: B3, F#4, G#4, E4
        };

        // Standard timing: shorter notes with longer holds on the final note of each change
        int noteDurations[16] = {
            800, 800, 800, 1600,
            800, 800, 800, 1600,
            800, 800, 800, 1600,
            800, 800, 800, 1800};

        // Play the 16-note melody smoothly
        for (int i = 0; i < 16; i++)
        {
            tone(PIN_BUZZER, westminsterNotes[i]);
            delay(noteDurations[i]);
            noTone(PIN_BUZZER);
            delay(80); // Breathing gap between notes
        }

        // 2. Dramatic pause before the hour strikes
        delay(1200);

        // 3. Strike the deep, resonant "bong" once per hour
        for (int h = 0; h < hour12; h++)
        {
            tone(PIN_BUZZER, 930); // Deep C3 frequency mimics a heavy bronze bell
            delay(200);
            noTone(PIN_BUZZER);

            // Pause between successive bongs (skip delay on the final strike)
            if (h < hour12 - 1)
            {
                delay(800);
            }
        }
    }

    void playAlarmChime()
    {
        if (!_enabled)
        {
            return;
        }
        // 1. Rising musical wake-up notes (C5, E5, G5, C6)
        int notes[] = {523, 659, 784, 1046};
        for (int i = 0; i < 4; i++)
        {
            tone(PIN_BUZZER, notes[i]);
            delay(100);
        }
        noTone(PIN_BUZZER);
        delay(80);

        // 2. Urgent double-beep finish (A5 note)
        tone(PIN_BUZZER, 880);
        delay(120);
        noTone(PIN_BUZZER);
        delay(80);
        tone(PIN_BUZZER, 880);
        delay(120);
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
