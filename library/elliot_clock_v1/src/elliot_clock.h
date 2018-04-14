#ifndef _elliot_clock_h_
#define _elliot_clock_h_

/**
 * A simple clock wired up with bodge wires on a punch board
 * - Arduino pro mini, 8 MHz
 * - 74HC595
 * - RGB LED, off the 595
 * - 2 red LED, off the 595
 * - 3 push buttons, off the 595
 * - buzzer
 * - DS1307 RTC module from Adafruit
 * - TM1637 4-digit LED module from 'China'
 * - 7805 regulator and slide switch, 9V snap for power.
 *
 * This depends on some of our other libraries:
 * - arduino_pro_mini
 * - bit_macros
*/

#include <inttypes.h>

#include "arduino_pro_mini.h"

#include "serial_ledswitch.h"

// RTC uses I2C bus (A4, A5)
// I have the Adafruit DS1307 RTC breakout board.
// library: https://learn.adafruit.com/ds1307-real-time-clock-breakout-board-kit/arduino-library
#include <RTClib.h>

// TM1637 4 digit led display
// https://github.com/avishorp/TM1637
#include <TM1637Display.h>

class elliot_clock {
    public:
        ledsw           *led_sw;
        ArduinoLED      *arduino_led;
        PiezoBuzzer     *buzzer;
        RTC_DS1307      *rtc;
        TM1637Display   *digits;

        elliot_clock();
        void begin();
};

#endif
