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
 */

#include "arduino_pro_mini.h"
#include "serial_ledswitch.h"

#define PIN_595_SER     2
#define PIN_595_SRCLK   3
#define PIN_595_RCLK    4

#define PIN_DISPLAY_DIO 5
#define PIN_DISPLAY_CLK 6
   
#define PIN_BUZZER      9
#define PIN_SW_IN       10

// RTC uses I2C bus (A4, A5)
// I have the Adafruit DS1307 RTC breakout board.
// library: https://learn.adafruit.com/ds1307-real-time-clock-breakout-board-kit/arduino-library
#include <RTClib.h>
RTC_DS1307 rtc;

// TM1637 4 digit led display
// https://github.com/avishorp/TM1637
#include <TM1637Display.h>
TM1637Display digits(PIN_DISPLAY_CLK, PIN_DISPLAY_DIO);  



// masks for 595 port pins (see schematic)
#define SW_1            0x80
#define SW_2            0x40
#define SW_3            0x20
#define BUTTON_MASK     0xE0
#define BUTTON_COUNT    3
int button_masks[BUTTON_COUNT] = { SW_1, SW_2, SW_3 };

#define LED_1           0x10
#define LED_2           0x08
#define LED_B           0x04
#define LED_R           0x02
#define LED_G           0x01


// For the switch on the rotary encoder https://github.com/NicoHood/PinChangeInterrupt
#include "PinChangeInterrupt.h"

#ifndef _bit_macros_
#define _bit_macros_
// TODO: these macros do not really belong here, but we don't have a standard shift register libary yet
// macros for setting or clearing a bit or bit mask of bits.
static inline void set_bit(unsigned int *x, unsigned int mask) {
  *x |= mask;
}
static inline void clear_bit(unsigned int *x, unsigned int mask) {
  *x &= ~mask;
}
static inline void toggle_bit(unsigned int *x, unsigned int mask) {
  *x ^= mask; 
}
static inline int test_bit(unsigned int *x, unsigned int mask) {
  return (*x & mask);
}
#endif

volatile unsigned int _595_port = 0;

void write_595() {
  shiftOut(PIN_595_SER, PIN_595_SRCLK, LSBFIRST, _595_port);
  digitalWrite(PIN_595_RCLK, HIGH);
  digitalWrite(PIN_595_RCLK, LOW);
  digitalWrite(PIN_595_SER, LOW);
}


void lamp_test() {
  set_bit(&_595_port, LED_1);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_1);
  write_595();
  delay(100);

  set_bit(&_595_port, LED_2);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_2);
  write_595();
  delay(100);

  set_bit(&_595_port, LED_B);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_B);
  write_595();
  delay(100);

  set_bit(&_595_port, LED_R);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_R);
  write_595();
  delay(100);

  set_bit(&_595_port, LED_G);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_G);
  write_595();
  delay(100);

  led_on();
  delay(100);
  led_off();
  delay(100);
}

void click_sound() {
  led_on();
  tone(PIN_BUZZER, 1568, 20); // G6
  led_off();
}

void error_sound() {
  led_on();
  tone(PIN_BUZZER, 103, 600); // G2
  led_off();
}

int pressed_button = 0;
void button_pressed() {
  // debounce the switch
  delay(6);

  // not actually a switch presss
  if (digitalRead(PIN_SW_IN) == LOW) {
    return;
  }
  pressed_button = 0;
  // for each switch, test to see if it is pressed.
  for (int i = 0; i < BUTTON_COUNT; i++) {
    clear_bit(&_595_port, BUTTON_MASK);
    set_bit(&_595_port, button_masks[i]);
    write_595();
    if (digitalRead(PIN_SW_IN) == HIGH) {
      pressed_button |= button_masks[i];
//      break;
    }
  }
  // restore switch pins to be all on
  set_bit(&_595_port, BUTTON_MASK);
  write_595();
}


void setup() {
  pinMode(PIN_595_SER, OUTPUT);
  pinMode(PIN_595_SRCLK, OUTPUT);
  pinMode(PIN_595_RCLK, OUTPUT);
  pinMode(PIN_DISPLAY_DIO, OUTPUT);
  pinMode(PIN_DISPLAY_CLK, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SW_IN, INPUT_PULLUP);

  digitalWrite(PIN_595_RCLK, LOW);
  set_bit(&_595_port, BUTTON_MASK);
  write_595();
  attachPinChangeInterrupt(digitalPinToPinChangeInterrupt(PIN_SW_IN), button_pressed, RISING);


//  lamp_test();

  if (!rtc.begin()) {
    error_sound();
  }
  if (! rtc.isrunning()) {
    // sets the RTC to the date & time this sketch was compiled
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  
  digits.setBrightness(0x0a);
}


void flash_red_leds() {
  set_bit(&_595_port, LED_1);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_1);
  write_595();
  delay(100);

  set_bit(&_595_port, LED_2);
  write_595();
  delay(100);
  clear_bit(&_595_port, LED_2);
  write_595();
  delay(100);
}

void handle_buttons() {
  if (pressed_button > 0) {
    if (pressed_button & SW_1) {
      toggle_bit(&_595_port, LED_B);
    }
    if (pressed_button & SW_2) {
      toggle_bit(&_595_port, LED_R);      
    }
    if (pressed_button & SW_3) {
      toggle_bit(&_595_port, LED_G);      
    }
    write_595();

    click_sound();  
    pressed_button = 0;
  }
}

DateTime currentTime;
void read_time() {
  currentTime = rtc.now();
  int h = currentTime.hour();
  int m = currentTime.minute();
  int s = currentTime.second();
  int value = (h * 100) + m;
  int dots = (s % 2 == 0) ? 0x40: 0x00;
  digits.showNumberDecEx(value, dots, true);
  
//  d[0] = (h > 9) ? h / 10 : 0;
//  d[1] = h % 10;
//  d[2] = (m > 9) ? m / 10 : 0;
//  d[3] = m % 10;
//  digits.setSegments(d);
}

void loop() {
//  flash_red_leds();
  handle_buttons();
  read_time();
  delay(500);
}


//int dots = 0x00;
//int value = 0;
//void loop()
//{
//  if (dots == 0) {
//    dots = 0x40;
//  }
//  else {
//    dots = 0x00;
//  }
//  // 0x40 for decimal ex shows decimal places on this
//  value+= 1;
//  if (value > 9999) { value = 0; }  
//  digits.showNumberDecEx(value, dots, true);
//  delay(500);
//}
