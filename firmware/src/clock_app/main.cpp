#include "hardware.h"

// Since we just sleep between moving the motor, this allows for fine adjustments if needed.
#define ADJ 0UL

// For 4096 steps/rev (1:64 gear reduction, and 64 half steps per revolution)
// For a clock to make it move one full revolution every 60 seconds, we need to make 4096 steps in 60 seconds, which is 68.2667 steps per second.
// we need about 2ms

const int MOTOR_DELAY = 4; // in milliseconds
constexpr unsigned long PAUSE_US = (60UL * 1000UL * 1000UL) / 4096UL + ADJ;
constexpr unsigned long FAST_PAUSE_US = 2000UL;
constexpr unsigned long MOTOR_STEP_PAUSE_US = 4000UL;

volatile bool buttonPressed = false;
uint8_t currentLedState = 0x00;
unsigned long lastFastStepTimeUs = 0;
unsigned long lastNormalStepTimeUs = 0;

// Tracking Time via Motor Steps
// 4096 steps per minute = ~68.2667 steps per second
constexpr float STEPS_PER_SECOND = 4096.0f / 60.0f;

uint32_t bootUnixTime = 0;    // Timestamp when the clock started up
int32_t targetStepCount = 0;  // How many steps the motor *should* have taken
int32_t currentStepCount = 0; // How many steps the motor has actually taken

// Tracker to prevent the hourly chime from firing repeatedly during that 1-second window
int lastChimedHour = -1;

void buttonISR()
{
    buttonPressed = true;
}

void setup()
{
    buzzer.begin();
    shiftReg.begin();
    clockMotor.begin();

    // Initialize I2C and the DS1307 RTC Breakout
    if (!rtc.begin())
    {
        buzzer.errorSound();
    }

    DateTime now = rtc.now();
    bootUnixTime = now.unixtime();
    currentStepCount = 0;

    // Sync the LED state to the buzzer's initial default startup state (Enabled)
    if (buzzer.isEnabled())
    {
        currentLedState &= ~LED_G;
    }
    else
    {
        currentLedState |= LED_G;
    }

    attachInterrupt(digitalPinToInterrupt(PIN_SW_IN), buttonISR, RISING);
    shiftReg.primeMatrix(currentLedState);

    lastFastStepTimeUs = micros();
    lastNormalStepTimeUs = micros();
}

void loop()
{
    unsigned long currentMicros = micros();
    DateTime now = rtc.now();

    // Give the motor class a heartbeat to handle its power-down timers
    clockMotor.update();

    // ==========================================
    // 1. HOURLY CHIME TRIGGER (NEW)
    // ==========================================
    // Triggers exactly on the hour mark (e.g., xx:00:00)
    if (now.minute() == 0 && now.second() == 0)
    {
        if (now.hour() != lastChimedHour)
        {

            // NIGHT MODE FILTER: Only chime between 8 AM and 9 PM (21:00) inclusive
            if (now.hour() >= 8 && now.hour() <= 21)
            {
                if (buzzer.isEnabled())
                {
                    // Sound Active: Play the standard audio melody
                    buzzer.playHourlyChime();
                }
                else
                {
                    // Muted Mode: Execute a silent visual flash instead!
                    // We toggle the physical register back and forth a few times
                    for (uint8_t i = 0; i < 3; i++)
                    {
                        // Flash Red LED ON
                        shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState | LED_R);
                        delay(150);

                        // FIXED: Added parenthesis to protect background tracking flags
                        shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | (currentLedState & ~LED_R));
                        delay(150);
                    }
                }
            }

            lastChimedHour = now.hour(); // Lock it out for the rest of this hour
        }
    }

    // ==========================================
    // 2. STANDARD TRACKING (CRUISE CONTROL IS OFF)
    // ==========================================
    if (!(currentLedState & (LED_1 | LED_2)))
    {
        uint32_t elapsedSeconds = now.unixtime() - bootUnixTime;
        targetStepCount = (int32_t)(elapsedSeconds * STEPS_PER_SECOND);

        if (currentStepCount < targetStepCount)
        {
            if (currentMicros - lastNormalStepTimeUs >= MOTOR_STEP_PAUSE_US)
            {
                lastNormalStepTimeUs = currentMicros;

                // ACOUSTIC CLOCK TICK/TOCK GENERATOR ---
                static uint32_t lastSoundSecond = 0;
                if (now.second() != lastSoundSecond)
                {
                    buzzer.clockTick(now.second());
                    lastSoundSecond = now.second(); // Lock it out for the rest of this second
                }

                clockMotor.step(-1); // Advance forward
                currentStepCount++;
            }
        }
    }

    // ==========================================
    // 3. CRUISE CONTROL MODE (TIME ADJUSTMENT)
    // ==========================================
    else if (currentLedState & LED_1) // Rapid Reverse
    {
        if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
        {
            lastFastStepTimeUs += FAST_PAUSE_US;
            clockMotor.step(1);

            // Re-zero the sync baseline on manual adjustment
            DateTime now = rtc.now();
            bootUnixTime = now.unixtime();
            currentStepCount = 0;
        }
    }
    else if (currentLedState & LED_2) // Rapid Forward
    {
        if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
        {
            lastFastStepTimeUs += FAST_PAUSE_US;
            clockMotor.step(-1);

            DateTime now = rtc.now();
            bootUnixTime = now.unixtime();
            currentStepCount = 0;
        }
    }

    // ==========================================
    // 4. UI AND INTERRUPT MANAGEMENT
    // ==========================================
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

                if (currentLedState & (LED_1 | LED_2))
                {
                    // If cruise control was active, Button 3 handles standard Stop/Save
                    currentLedState &= ~(LED_1 | LED_2);
                }
                else
                {
                    // 1. Flip the audio state cleanly inside the object
                    buzzer.toggleEnabled();

                    // 2. Drive the Green LED tracking bit based directly on the new state
                    if (buzzer.isEnabled())
                    {
                        currentLedState &= ~LED_G; // Turn green LED bit OFF
                    }
                    else
                    {
                        currentLedState |= LED_G; // Turn green LED bit ON
                    }
                }

                // 3. Immediately flash the shift register so the physical LED reflects the change
                shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);

                shiftReg.waitForRelease(currentLedState);
                // DateTime now = rtc.now();
                // bootUnixTime = now.unixtime();
                // currentStepCount = 0;
            }
        }

        shiftReg.primeMatrix(currentLedState);

        // Clear out any nested interrupt flags that queued up in hardware while processing
        EIFR = bit(INTF0);

        buttonPressed = false;
    }
}
