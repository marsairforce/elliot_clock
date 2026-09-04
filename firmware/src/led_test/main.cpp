#include "hardware.h"

volatile bool buttonPressed = false;
uint8_t currentLedState = 0x00;

void buttonISR()
{
    buttonPressed = true;
}

void setup()
{

    buzzer.begin();
    shiftReg.begin();

    // Attach native hardware INT0 on rising edge
    attachInterrupt(digitalPinToInterrupt(PIN_SW_IN), buttonISR, RISING);

    currentLedState ^= LED_1;
    // Initial default listening state : All 3 switches powered HIGH,
    shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);
}

void loop()
{
    if (buttonPressed)
    {
        uint8_t btn = shiftReg.scanButtons(currentLedState);

        if (btn != 0)
        {
            // Immediate feedback on buzzer
            buzzer.clickSound();

            // Immediate feedback on LEDs
            if (btn == shiftReg.SW_1)
            {
                currentLedState ^= LED_R;
            }
            else if (btn == shiftReg.SW_2)
            {
                currentLedState ^= LED_G;
            }
            else if (btn == shiftReg.SW_3)
            {
                currentLedState ^= LED_B;
            }

            // 5. NOW block until they take their finger off the button
            shiftReg.waitForRelease(currentLedState);
        }
        else
        {
            // Instantly apply the toggled LED state to the shift register
            shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);
        }

        buttonPressed = false;
    }

    // TODO: this causes the buttons to be less responsive
    currentLedState ^= LED_1;
    currentLedState ^= LED_2;
    shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);
    delay(500);
}
