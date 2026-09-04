#pragma once
#include <Arduino.h>
#include <SPI.h>

template <uint8_t PinRclk, uint8_t PinSwIn>
class ShiftRegister595
{
public:
    static constexpr uint8_t SW_1 = 0x80;
    static constexpr uint8_t SW_2 = 0x40;
    static constexpr uint8_t SW_3 = 0x20;

    void begin()
    {
        pinMode(PinRclk, OUTPUT);
        digitalWrite(PinRclk, HIGH);
        pinMode(PinSwIn, INPUT);

        SPI.begin();
        SPI.beginTransaction(SPISettings(4000000, LSBFIRST, SPI_MODE0));
    }

    void write(uint8_t data)
    {
        digitalWrite(PinRclk, LOW);
        SPI.transfer(data);
        digitalWrite(PinRclk, HIGH);
    }

    // 1. Instantly checks the matrix and returns the pressed switch mask
    uint8_t scanButtons(uint8_t currentLedState)
    {
        delay(50); // Initial mechanical bounce filter

        // Isolate and test SW_1
        write(SW_1 | currentLedState);
        delayMicroseconds(5);
        if (digitalRead(PinSwIn) == HIGH)
            return SW_1;

        // Isolate and test SW_2
        write(SW_2 | currentLedState);
        delayMicroseconds(5);
        if (digitalRead(PinSwIn) == HIGH)
            return SW_2;

        // Isolate and test SW_3
        write(SW_3 | currentLedState);
        delayMicroseconds(5);
        if (digitalRead(PinSwIn) == HIGH)
            return SW_3;

        return 0; // Glitch or no button matched
    }

    // Actively checks if a specific button is STILL being physically held down
    bool isPressed(uint8_t buttonMask, uint8_t currentLedState)
    {
        // Energize only the button line we care about
        write(buttonMask | currentLedState);
        delayMicroseconds(5); // Settle line
        return (digitalRead(PinSwIn) == HIGH);
    }

    // Safely re-energizes all button paths to listen for the next interrupt
    void primeMatrix(uint8_t currentLedState)
    {
        write(SW_1 | SW_2 | SW_3 | currentLedState);
    }

    // 2. Blocks execution until all buttons are physically released
    void waitForRelease(uint8_t currentLedState)
    {
        // Re-prime immediately so the holding loop checks the complete matrix
        write(SW_1 | SW_2 | SW_3 | currentLedState);

        // While any button line is still pulling PinSwIn high, block here!
        while (digitalRead(PinSwIn) == HIGH)
        {
            // Do nothing, wait for physical release
        }

        delay(50); // Absorb mechanical release contact bounce
    }
};
