#include "hardware.h"

// Since we just sleep between moving the motor, this allows for fine adjustments if needed.
#define ADJ 0UL

// For 4096 steps/rev (1:64 gear reduction, and 64 half steps per revolution)
// For a clock to make it move one full revolution every 60 seconds, we need to make 4096 steps in 60 seconds, which is 68.2667 steps per second.
// we need about 2ms

const int MOTOR_DELAY = 4; // in milliseconds
constexpr unsigned long PAUSE_US = (60UL * 1000UL * 1000UL) / 4096UL + ADJ;

constexpr unsigned long FAST_PAUSE_US = 2000UL;

volatile bool buttonPressed = false;
uint8_t currentLedState = 0x00;

unsigned long lastStepTimeUs = 0;

// Track the timing interval for the rapid-advancement mode independently
unsigned long lastFastStepTimeUs = 0;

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

    // currentLedState ^= LED_1;
    //  Initial default listening state : All 3 switches powered HIGH,
    shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);

    clockMotor.begin();
    lastStepTimeUs = micros();
}

void loop()
{
    unsigned long currentMicros = micros();

    // 1. STANDARD TRACKING: Only operates if fast travel modes are turned OFF
    if (!(currentLedState & (LED_1 | LED_2)))
    {
        if (currentMicros - lastStepTimeUs >= PAUSE_US)
        {
            lastStepTimeUs += PAUSE_US;
            clockMotor.step();
        }
    }

    // 2. STATEFUL CRUISE CONTROL: Fast advancement modes
    else if (currentLedState & LED_1) // Rapid Forward
    {
        if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
        {
            lastFastStepTimeUs += FAST_PAUSE_US;
            clockMotor.step(1);
            lastStepTimeUs = currentMicros; // Keep standard clock baseline reset while adjusting
        }
    }
    else if (currentLedState & LED_2) // Rapid Reverse
    {
        if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
        {
            lastFastStepTimeUs += FAST_PAUSE_US;
            clockMotor.step(-1);
            lastStepTimeUs = currentMicros; // Keep standard clock baseline reset while adjusting
        }
    }

    // 3. INTERRUPT EVENT PROCESSSING
    if (buttonPressed)
    {
        uint8_t btn = shiftReg.scanButtons(currentLedState);

        if (btn != 0)
        {
            buzzer.clickSound();

            if (btn == shiftReg.SW_1)
            {
                // Toggle stateful fast forward mode
                currentLedState ^= LED_1;
                // Mutually exclusive: turn off reverse if forward is activated
                currentLedState &= ~LED_2;

                // Clear the hold-loop logic entirely to prevent trapping the code
                shiftReg.waitForRelease(currentLedState);
                lastFastStepTimeUs = micros();
            }
            else if (btn == shiftReg.SW_2)
            {
                // Toggle stateful fast reverse mode
                currentLedState ^= LED_2;
                // Mutually exclusive: turn off forward if reverse is activated
                currentLedState &= ~LED_1;

                shiftReg.waitForRelease(currentLedState);
                lastFastStepTimeUs = micros();
            }
            else if (btn == shiftReg.SW_3)
            {
                // Optional: Emergency stop or kill all adjustments
                currentLedState &= ~(LED_1 | LED_2);
                shiftReg.waitForRelease(currentLedState);
                lastStepTimeUs = micros();
            }
        }

        shiftReg.primeMatrix(currentLedState);
        buttonPressed = false;
    }
}