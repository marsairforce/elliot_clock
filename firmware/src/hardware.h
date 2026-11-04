#pragma once
/**
 * Recycling the simple clock wired up with bodge wires on a punch board
 * - Arduino pro mini, 8 MHz
 * - 74HC595
 * - RGB LED, off the 595
 * - 2 red LED, off the 595
 * - 3 push buttons, off the 595
 * - buzzer
 * - DS1307 RTC module from Adafruit
 * - [X] This is gone TM1637 4-digit LED module from 'China'
 * - [X] This is gone 7805 regulator and slide switch, 9V snap for power.
 * - I deleted 595 EN pin, just tied OE to Vdd.
 * - USB-C breakout board for power
 * - 6 pin header to attach ULN2003A driver module for small 28BYJ-48 stepper motor in the 3D printed gear clock chassis
 * - Rewired the switch interrupt to go to pin D2 input, because this has built-in hardware interrupt support.
 * - Rewired the 74HC595 to attach to ping 10..13, because these are the built-in SPI peripheral pins, which is faster and less work than bit banging.
 */
#include <Arduino.h>

// Stepper motor controller
#define MOTOR_IN1 8
#define MOTOR_IN2 7
#define MOTOR_IN3 6
#define MOTOR_IN4 5

// shift register to drive the butons and LEDs
#define PIN_595_RCLK 10
#define PIN_BUZZER 9
#define PIN_SW_IN 2

// RTC uses I2C bus (A4, A5)
// I have the Adafruit DS1307 RTC breakout board.
// library: https://learn.adafruit.com/ds1307-real-time-clock-breakout-board-kit/arduino-library

#include <Wire.h>
#include <RTClib.h> // Adafruit RTC Library
RTC_DS1307 rtc;

#include "buzzer.h"
PiezoBuzzer buzzer(PIN_BUZZER);

#define LED_1 0x10 // Reverse cruise indicator
#define LED_2 0x08 // Forward cruise indicator
#define LED_B 0x04
#define LED_R 0x02
#define LED_G 0x01

#define BUTTON_MASK SW_1 | SW_2 | SW_3

#include "ShiftRegister595.h"
ShiftRegister595<PIN_595_RCLK, PIN_SW_IN> shiftReg;

#include "Stepper28BYJ.h"
// Instantiate the motor class.
// Change the final parameter to -1 for the v1.1 chassis, or 1 for the v1 chassis!
Stepper28BYJ<MOTOR_IN1, MOTOR_IN2, MOTOR_IN3, MOTOR_IN4, -1> clockMotor;

#include <EEPROM.h>

// Alarm Data Structure
struct Alarm
{
    bool enabled;
    uint8_t hour;
    uint8_t minute;
    uint8_t daysMask; // Bitmask: Sun=0, Mon=1, Tue=2, Wed=3, Thu=4, Fri=5, Sat=6
};

#define NUM_ALARMS 5
Alarm alarms[NUM_ALARMS];
const int EEPROM_ALARMS_START_ADDR = 10; // Start after system variables
