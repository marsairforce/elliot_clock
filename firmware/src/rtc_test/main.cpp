#include "hardware.h"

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

void setup()
{
    buzzer.begin();
    shiftReg.begin();
    clockMotor.begin();

    Serial.begin(115200);
    while (!Serial)
        delay(10);

    Serial.println(F("\n========================================"));
    Serial.println(F("    DS1307 RTC Interactive Calibration  "));
    Serial.println(F("========================================"));

    if (!rtc.begin())
    {
        Serial.println(F("CRITICAL ERROR: Could not find DS1307. Check your wire-wrap I2C pins!"));
        while (1)
            ;
    }

    printCurrentTime();

    // 1. DATE PROMPT
    Serial.println(F("\nEnter current date (Or press ENTER to keep current date)"));
    Serial.print(F("Format [YYYY-MM-DD]: ")); // Prompt on the current line

    String dateInput = readLine();
    int year = 0, month = 0, day = 0;
    bool setDate = false;

    if (dateInput.length() > 0)
    {
        // Parse dash-separated string
        int firstDash = dateInput.indexOf('-');
        int secondDash = dateInput.indexOf('-', firstDash + 1);
        if (firstDash != -1 && secondDash != -1)
        {
            year = dateInput.substring(0, firstDash).toInt();
            month = dateInput.substring(firstDash + 1, secondDash).toInt();
            day = dateInput.substring(secondDash + 1).toInt();
            setDate = true;
            Serial.print(F("-> Parsed Date: "));
            Serial.print(year);
            Serial.print('-');
            Serial.print(month);
            Serial.print('-');
            Serial.println(day);
        }
        else
        {
            Serial.println(F("-> Invalid format! Skipping date modification."));
        }
    }
    else
    {
        Serial.println(F("-> Date modification skipped."));
    }

    // 2. TIME PROMPT
    Serial.println(F("\nEnter current time (Or press ENTER to keep current time)"));
    Serial.print(F("Format [HH:MM:SS] (24-hour): ")); // Prompt on the current line

    String timeInput = readLine();
    int hour = 0, minute = 0, second = 0;
    bool setTime = false;

    if (timeInput.length() > 0)
    {
        // Support colons or dashes for time entry dynamically
        char delimiter = timeInput.indexOf(':') != -1 ? ':' : '-';
        int firstSep = timeInput.indexOf(delimiter);
        int secondSep = timeInput.indexOf(delimiter, firstSep + 1);

        if (firstSep != -1 && secondSep != -1)
        {
            hour = timeInput.substring(0, firstSep).toInt();
            minute = timeInput.substring(firstSep + 1, secondSep).toInt();
            second = timeInput.substring(secondSep + 1).toInt();
            setTime = true;
            Serial.print(F("-> Parsed Time: "));
            Serial.print(hour);
            Serial.print(':');
            Serial.print(minute);
            Serial.print(':');
            Serial.println(second);
        }
        else
        {
            Serial.println(F("-> Invalid format! Skipping time modification."));
        }
    }
    else
    {
        Serial.println(F("-> Time modification skipped."));
    }

    // 3. EXECUTE ADJUSTMENT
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
        Serial.println(F("\n[SUCCESS] RTC updated."));
    }
    else
    {
        Serial.println(F("\nNo adjustments submitted. RTC untouched."));
    }

    printCurrentTime();
    Serial.println(F("\nCalibration complete. Ticking loop starting..."));
}

void loop()
{
    printCurrentTime();
    delay(1000);
}
