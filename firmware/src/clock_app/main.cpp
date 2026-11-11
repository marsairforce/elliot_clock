#include "hardware.h"

// For 4096 steps/rev (1:64 gear reduction, and 64 half steps per revolution)
// For a clock to make it move one full revolution every 60 seconds, we need to make 4096 steps in 60 seconds, which is 68.2667 steps per second.
// we need about 2ms

// time between trying to read the RTC
constexpr unsigned long RTC_READ_DELAY = 50;

// Cruise control timeout: 60 minutes in milliseconds (60 * 60 * 1000)
constexpr unsigned long CRUISE_TIMEOUT_MS = 3600000UL;
unsigned long cruiseControlStartMs = 0;

volatile bool buttonPressed = false;
uint8_t currentLedState = 0x00;
unsigned long lastFastStepTimeUs = 0;
unsigned long lastNormalStepTimeUs = 0;

uint32_t bootUnixTime = 0;    // Timestamp when the clock started up
int32_t targetStepCount = 0;  // How many steps the motor *should* have taken
int32_t currentStepCount = 0; // How many steps the motor has actually taken

// Tracker to prevent the hourly chime from firing repeatedly during that 1-second window
int lastChimedHour = -1;

// Tracks minute to prevent an alarm from firing multiple times within the same minute
int lastTriggeredMinute = -1;

void buttonISR()
{
    buttonPressed = true;
}

void loadAlarms()
{
    for (int i = 0; i < NUM_ALARMS; i++)
    {
        int addr = EEPROM_ALARMS_START_ADDR + (i * 4);
        alarms[i].enabled = (EEPROM.read(addr) == 1);
        alarms[i].hour = EEPROM.read(addr + 1);
        alarms[i].minute = EEPROM.read(addr + 2);
        alarms[i].daysMask = EEPROM.read(addr + 3);

        // Sanity check for uninitialized EEPROM (e.g. 255)
        if (alarms[i].hour > 23)
            alarms[i].hour = 7;
        if (alarms[i].minute > 59)
            alarms[i].minute = 0;
        if (alarms[i].daysMask == 0 || alarms[i].daysMask > 127)
        {
            alarms[i].daysMask = 0b00111110; // Default: Weekdays (Mon-Fri)
            alarms[i].enabled = false;
        }
    }
}

void saveAlarm(int index)
{
    int addr = EEPROM_ALARMS_START_ADDR + (index * 4);
    EEPROM.update(addr, alarms[index].enabled ? 1 : 0);
    EEPROM.update(addr + 1, alarms[index].hour);
    EEPROM.update(addr + 2, alarms[index].minute);
    EEPROM.update(addr + 3, alarms[index].daysMask);
}

// ==========================================
// INTERACTIVE SERIAL MENU & HELPER FUNCTIONS
// ==========================================

// Reads input character-by-character, echoes it back, and blocks until Enter
String readLine()
{
    String input = "";
    while (true)
    {
        if (Serial.available() > 0)
        {
            char c = Serial.read();

            // Handle Backspace (ASCII 8 or 127)
            if (c == 8 || c == 127)
            {
                if (input.length() > 0)
                {
                    input.remove(input.length() - 1);
                    Serial.print(F("\b \b")); // Wipe character from terminal visually
                }
                continue;
            }

            // Handle Enter key / Line endings
            if (c == '\n' || c == '\r')
            {
                Serial.println(); // Push terminal to next line on submission

                // Flush out any remaining carriage returns/newlines waiting behind
                delay(10);
                if (Serial.peek() == '\n' || Serial.peek() == '\r')
                    Serial.read();

                return input;
            }

            // Printable characters: Echo back to user and save
            if (c >= 32 && c <= 126)
            {
                Serial.print(c);
                input += c;
            }
        }
    }
}

void printCurrentTime()
{
    if (!rtc.isrunning())
    {
        Serial.println(F("[WARNING] RTC oscillator is STOPPED! Battery may be dead or missing."));
        return;
    }
    DateTime now = rtc.now();
    Serial.print(F("Current RTC Time: "));
    Serial.print(now.year(), DEC);
    Serial.print('-');
    if (now.month() < 10)
        Serial.print('0');
    Serial.print(now.month(), DEC);
    Serial.print('-');
    if (now.day() < 10)
        Serial.print('0');
    Serial.print(now.day(), DEC);
    Serial.print(F(" "));
    if (now.hour() < 10)
        Serial.print('0');
    Serial.print(now.hour(), DEC);
    Serial.print(':');
    if (now.minute() < 10)
        Serial.print('0');
    Serial.print(now.minute(), DEC);
    Serial.print(':');
    if (now.second() < 10)
        Serial.print('0');
    Serial.print(now.second(), DEC);
    Serial.println();
}

void printMenu()
{

    // ANSI Escape Code: Clear screen (\033[2J) and move cursor to row 1, col 1 (\033[H)
    Serial.print(F("\033[2J\033[H"));

    Serial.println(F("\n=================================="));
    Serial.println(F("       3D GEAR CLOCK MENU         "));
    Serial.println(F("=================================="));
    Serial.println(F(" [1] - Read current time"));
    Serial.println(F(" [2] - Set Date only (YYYY-MM-DD)"));
    Serial.println(F(" [3] - Set Time only (HH:MM:SS)"));
    Serial.println(F(" [4] - Set Both Date & Time"));
    Serial.println(F(" [5] - Configure Alarms (1-5)"));
    Serial.println(F(" [6] - Manual Hand Position / Step Drive"));
    Serial.println(F(" [h] - Show this menu"));
    Serial.println(F("=================================="));
}

void printAlarmStatus()
{
    Serial.println(F("\n--- Alarm Status ---"));
    const char *dayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

    for (int i = 0; i < NUM_ALARMS; i++)
    {
        Serial.print(F("Alarm "));
        Serial.print(i + 1);
        Serial.print(F(": "));
        if (alarms[i].enabled)
        {
            Serial.print(F("ON  ["));
            if (alarms[i].hour < 10)
                Serial.print('0');
            Serial.print(alarms[i].hour);
            Serial.print(':');
            if (alarms[i].minute < 10)
                Serial.print('0');
            Serial.print(alarms[i].minute);
            Serial.print(F("] Days: "));

            for (int d = 0; d < 7; d++)
            {
                if (alarms[i].daysMask & (1 << d))
                {
                    Serial.print(dayNames[d]);
                    Serial.print(' ');
                }
            }
            Serial.println();
        }
        else
        {
            Serial.println(F("OFF"));
        }
    }
}

void handleSerialMenu()
{
    if (Serial.available() > 0)
    {
        char cmd = Serial.read();

        // [1] Read Current Time
        if (cmd == '1' || cmd == 'r' || cmd == 'R')
        {
            printCurrentTime();
        }
        // [2] Set Date Only
        else if (cmd == '2')
        {
            Serial.println(F("\n--- Set Date Only ---"));
            Serial.print(F("Enter date [YYYY-MM-DD]: "));

            String dateInput = readLine();
            if (dateInput.length() > 0)
            {
                int firstDash = dateInput.indexOf('-');
                int secondDash = dateInput.indexOf('-', firstDash + 1);
                if (firstDash != -1 && secondDash != -1)
                {
                    int year = dateInput.substring(0, firstDash).toInt();
                    int month = dateInput.substring(firstDash + 1, secondDash).toInt();
                    int day = dateInput.substring(secondDash + 1).toInt();

                    DateTime current = rtc.now();
                    rtc.adjust(DateTime(year, month, day, current.hour(), current.minute(), current.second()));
                    Serial.println(F("[SUCCESS] Date updated successfully."));
                }
                else
                {
                    Serial.println(F("[ERROR] Invalid format! Use YYYY-MM-DD."));
                }
            }
            else
            {
                Serial.println(F("Cancelled."));
            }
            printCurrentTime();
        }
        // [3] Set Time Only
        else if (cmd == '3')
        {
            Serial.println(F("\n--- Set Time Only ---"));
            Serial.print(F("Enter time [HH:MM:SS] (24-hour): "));

            String timeInput = readLine();
            if (timeInput.length() > 0)
            {
                char delimiter = timeInput.indexOf(':') != -1 ? ':' : '-';
                int firstSep = timeInput.indexOf(delimiter);
                int secondSep = timeInput.indexOf(delimiter, firstSep + 1);

                if (firstSep != -1 && secondSep != -1)
                {
                    int hour = timeInput.substring(0, firstSep).toInt();
                    int minute = timeInput.substring(firstSep + 1, secondSep).toInt();
                    int second = timeInput.substring(secondSep + 1).toInt();

                    DateTime current = rtc.now();
                    rtc.adjust(DateTime(current.year(), current.month(), current.day(), hour, minute, second));
                    Serial.println(F("[SUCCESS] Time updated successfully."));

                    // Re-sync the main clock loop tracking baseline immediately
                    DateTime newNow = rtc.now();
                    bootUnixTime = newNow.unixtime();
                    currentStepCount = 0;
                }
                else
                {
                    Serial.println(F("[ERROR] Invalid format! Use HH:MM:SS."));
                }
            }
            else
            {
                Serial.println(F("Cancelled."));
            }
            printCurrentTime();
        }
        // [4] Set Both Date & Time (Wizard)
        else if (cmd == '4' || cmd == 's' || cmd == 'S')
        {
            Serial.println(F("\n--- Interactive Full Calibration ---"));
            printCurrentTime();

            // Date Prompt
            Serial.println(F("\nEnter new date (Or press ENTER to skip)"));
            Serial.print(F("Format [YYYY-MM-DD]: "));
            String dateInput = readLine();
            int year = 0, month = 0, day = 0;
            bool setDate = false;

            if (dateInput.length() > 0)
            {
                int firstDash = dateInput.indexOf('-');
                int secondDash = dateInput.indexOf('-', firstDash + 1);
                if (firstDash != -1 && secondDash != -1)
                {
                    year = dateInput.substring(0, firstDash).toInt();
                    month = dateInput.substring(firstDash + 1, secondDash).toInt();
                    day = dateInput.substring(secondDash + 1).toInt();
                    setDate = true;
                }
            }

            // Time Prompt
            Serial.println(F("\nEnter new time (Or press ENTER to skip)"));
            Serial.print(F("Format [HH:MM:SS]: "));
            String timeInput = readLine();
            int hour = 0, minute = 0, second = 0;
            bool setTime = false;

            if (timeInput.length() > 0)
            {
                char delimiter = timeInput.indexOf(':') != -1 ? ':' : '-';
                int firstSep = timeInput.indexOf(delimiter);
                int secondSep = timeInput.indexOf(delimiter, firstSep + 1);
                if (firstSep != -1 && secondSep != -1)
                {
                    hour = timeInput.substring(0, firstSep).toInt();
                    minute = timeInput.substring(firstSep + 1, secondSep).toInt();
                    second = timeInput.substring(secondSep + 1).toInt();
                    setTime = true;
                }
            }

            // Execute
            if (setDate || setTime)
            {
                DateTime current = rtc.now();
                int finalYear = setDate ? year : current.year();
                int finalMonth = setDate ? month : current.month();
                int finalDay = setDate ? day : current.day();
                int finalHour = setTime ? hour : current.hour();
                int finalMin = setTime ? minute : current.minute();
                int finalSec = setTime ? second : current.second();

                rtc.adjust(DateTime(finalYear, finalMonth, finalDay, finalHour, finalMin, finalSec));
                Serial.println(F("\n[SUCCESS] RTC fully updated."));

                DateTime newNow = rtc.now();
                bootUnixTime = newNow.unixtime();
                currentStepCount = 0;
            }
            else
            {
                Serial.println(F("\nNo changes made."));
            }

            printCurrentTime();
        }
        // [5] Configure Alarms
        else if (cmd == '5')
        {
            printAlarmStatus();
            Serial.print(F("\nSelect alarm to configure (1-5, or 0 to cancel): "));
            String choiceStr = readLine();
            int alarmNum = choiceStr.toInt();

            if (alarmNum >= 1 && alarmNum <= NUM_ALARMS)
            {
                int idx = alarmNum - 1;
                Serial.print(F("Configuring Alarm "));
                Serial.println(alarmNum);

                // Toggle Enable
                Serial.print(F("Enable this alarm? (1 = ON, 0 = OFF): "));
                String enStr = readLine();
                if (enStr.length() > 0)
                {
                    alarms[idx].enabled = (enStr.toInt() == 1);
                }

                if (alarms[idx].enabled)
                {
                    // Set Time
                    Serial.print(F("Enter time [HH:MM]: "));
                    String timeStr = readLine();
                    int colonIdx = timeStr.indexOf(':');
                    if (colonIdx != -1)
                    {
                        alarms[idx].hour = timeStr.substring(0, colonIdx).toInt();
                        alarms[idx].minute = timeStr.substring(colonIdx + 1).toInt();
                    }

                    // Set Days Preset
                    Serial.println(F("Select Days Schedule:"));
                    Serial.println(F(" [1] Weekdays (Mon-Fri)"));
                    Serial.println(F(" [2] Weekends (Sat-Sun)"));
                    Serial.println(F(" [3] Every Day"));
                    Serial.print(F("Choice (1-3): "));
                    String dayPreset = readLine();

                    if (dayPreset == "1")
                        alarms[idx].daysMask = 0b00111110; // Mon-Fri
                    else if (dayPreset == "2")
                        alarms[idx].daysMask = 0b01000001; // Sat, Sun
                    else if (dayPreset == "3")
                        alarms[idx].daysMask = 0b01111111; // All days
                }

                saveAlarm(idx);
                Serial.println(F("[SUCCESS] Alarm updated and saved to EEPROM!"));
            }
            else
            {
                Serial.println(F("Cancelled."));
            }
        }
        // [6] Manual Hand Position & Minute Offset
        else if (cmd == '6')
        {
            Serial.println(F("\n--- Manual Hand Adjustment ---"));
            Serial.println(F("Controls the stepper motor directly to physical-align hands."));
            Serial.println(F(" [f] Forward 1 hour"));
            Serial.println(F(" [r] Reverse 1 hour"));
            Serial.println(F(" [m] Move by minutes (e.g., 5, -2, 0.5)"));
            Serial.println(F(" [x] Exit manual adjustment"));
            Serial.print(F("Select command [f/r/m/x]: "));

            String subCmd = readLine();
            subCmd.trim();

            if (subCmd.equalsIgnoreCase("f") || subCmd.equalsIgnoreCase("r"))
            {
                int8_t direction = subCmd.equalsIgnoreCase("f") ? -1 : 1;
                Serial.print(F("Moving 1 hour ... "));

                int32_t stepsToMove = STEPS_PER_REVOLUTION * 60;
                for (int32_t s = 0; s < stepsToMove; s++)
                {
                    clockMotor.step(direction);
                    delayMicroseconds(FAST_PAUSE_US); // 2ms torque-safe pulse window
                }
                Serial.println(F("Done."));
            }
            else if (subCmd.equalsIgnoreCase("m"))
            {
                Serial.print(F("Enter minutes to move (positive for forward, negative for reverse): "));
                String minStr = readLine();
                float minutesToMove = minStr.toFloat();

                if (minutesToMove != 0.0f)
                {
                    int8_t direction = (minutesToMove > 0) ? -1 : 1;

                    // 4096 steps per 1 minute of clock time
                    long totalSteps = (long)(abs(minutesToMove) * STEPS_PER_REVOLUTION);

                    Serial.print(F("Moving "));
                    Serial.print(minutesToMove);
                    Serial.print(F(" minutes ("));
                    Serial.print(totalSteps);
                    Serial.println(F(" steps)..."));

                    for (long s = 0; s < totalSteps; s++)
                    {
                        clockMotor.step(direction);
                        delayMicroseconds(FAST_PAUSE_US); // 2ms step pause
                    }
                    Serial.println(F("Finished minute adjustment."));
                }
                else
                {
                    Serial.println(F("Invalid or zero minutes."));
                }
            }

            // Re-zero baseline so the clock recalculates smoothly from the new hand position
            DateTime current = rtc.now();
            bootUnixTime = current.unixtime();
            currentStepCount = 0;

            Serial.println(F("[SUCCESS] Cruise control baseline re-synced."));
        }
        // [h] Show Menu
        else if (cmd == '\n' || cmd == '\r' || cmd == 'h' || cmd == 'H' || cmd == '?')
        {
            // Flush potential trailing newline character from CRLF line endings
            delay(10);
            if (Serial.peek() == '\n' || Serial.peek() == '\r')
            {
                Serial.read();
            }

            printMenu();
        }
    }
}

void setup()
{
    Serial.begin(9600);
    buzzer.begin();
    shiftReg.begin();
    clockMotor.begin();

    // Initialize I2C and the DS1307 RTC Breakout
    if (!rtc.begin())
    {
        buzzer.errorSound();
        Serial.println(F("ERROR: RTC connection failed!"));
    }

    loadAlarms(); // Pulls saved alarms from EEPROM into RAM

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

    Serial.println(F("Clock Initialized. Press 'h' or '?' for the menu."));
}

void loop()
{
    // Check for serial menu commands
    handleSerialMenu();

    unsigned long currentMicros = micros();

    static DateTime now = rtc.now();
    static unsigned long lastRtcCheckMs = 0;
    if (millis() - lastRtcCheckMs >= RTC_READ_DELAY)
    {
        lastRtcCheckMs = millis();
        now = rtc.now();
    }

    // ==========================================
    // MULTI-ALARM TRIGGER CHECKER
    // ==========================================
    DateTime nowRtcCheck = now;
    uint8_t currentDayOfWeek = nowRtcCheck.dayOfTheWeek(); // 0 = Sun, 1 = Mon... 6 = Sat
    int currentMinuteMark = (nowRtcCheck.hour() * 60) + nowRtcCheck.minute();

    if (nowRtcCheck.second() == 0 && currentMinuteMark != lastTriggeredMinute)
    {
        for (int i = 0; i < NUM_ALARMS; i++)
        {
            if (alarms[i].enabled &&
                nowRtcCheck.hour() == alarms[i].hour &&
                nowRtcCheck.minute() == alarms[i].minute)
            {
                // Check if today matches the alarm's day bitmask
                if (alarms[i].daysMask & (1 << currentDayOfWeek))
                {
                    // Execute alarm sequence
                    for (uint8_t b = 0; b < 5; b++)
                    {
                        buzzer.playAlarmChime();
                    }
                    lastTriggeredMinute = currentMinuteMark;
                    break; // Triggered one matching alarm for this minute
                }
            }
        }
    }

    // ==========================================
    // 1. HOURLY CHIME TRIGGER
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
                    DateTime now = rtc.now();
                    int hour12 = now.hour() % 12;
                    if (hour12 == 0)
                    {
                        hour12 = 12;
                    }
                    // Sound Active: Play the standard audio melody
                    buzzer.playHourlyChime(hour12);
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

                    lastSoundSecond = buzzer.clockTick(now.second());
                }

                clockMotor.step(-1); // Advance forward
                currentStepCount++;
            }
        }
    }

    // ==========================================
    // 3. CRUISE CONTROL MODE (TIME ADJUSTMENT)
    // ==========================================
    else if (currentLedState & (LED_1 | LED_2))
    {

        // SAFETY TIMEOUT: Automatically exit cruise control after 60 minutes

        // Check if millis() has rolled over since we started cruise control
        bool timeoutReached = false;

        if (millis() >= cruiseControlStartMs)
        {
            // Normal case: no rollover happened yet
            if (millis() - cruiseControlStartMs >= CRUISE_TIMEOUT_MS)
            {
                timeoutReached = true;
            }
        }
        else
        {
            // Rollover case: millis() wrapped around to 0, meaning we crossed the 49-day mark!
            // Total elapsed time = (time remaining before rollover) + (current millis() after rollover)
            unsigned long timeBeforeRollover = 0xFFFFFFFFUL - cruiseControlStartMs;
            unsigned long totalElapsed = timeBeforeRollover + millis();

            if (totalElapsed >= CRUISE_TIMEOUT_MS)
            {
                timeoutReached = true;
            }
        }
        if (timeoutReached)
        {
            currentLedState &= ~(LED_1 | LED_2);
            shiftReg.write(shiftReg.SW_1 | shiftReg.SW_2 | shiftReg.SW_3 | currentLedState);

            // Re-zero the sync baseline when it times out automatically
            bootUnixTime = now.unixtime();
            currentStepCount = 0;
        }

        else if (currentLedState & LED_1) // Rapid Reverse
        {
            if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
            {
                lastFastStepTimeUs += FAST_PAUSE_US;
                clockMotor.step(1);

                // Re-zero the sync baseline on manual adjustment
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

                bootUnixTime = now.unixtime();
                currentStepCount = 0;
            }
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

                // If cruise control was just turned ON, start the 1-hour countdown timer
                if (currentLedState & LED_1)
                {
                    cruiseControlStartMs = millis();
                }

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

                // If cruise control was just turned ON, start the 1-hour countdown timer
                if (currentLedState & LED_2)
                {
                    cruiseControlStartMs = millis();
                }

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
            }
        }

        shiftReg.primeMatrix(currentLedState);

        // Clear out any nested interrupt flags that queued up in hardware while processing
        EIFR = bit(INTF0);

        buttonPressed = false;
    }

    // Give the motor class a heartbeat to handle its power-down timers
    clockMotor.update();
}
