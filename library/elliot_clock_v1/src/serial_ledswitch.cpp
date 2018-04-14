#include "serial_ledswitch.h"

#include "bit_macros.h"

#include <Arduino.h>

// masks for 595 port pins (see schematic)
#define BUTTON_MASK     0xE0
#define BUTTON_COUNT    3
uint8_t button_masks[BUTTON_COUNT] = { SW_1, SW_2, SW_3 };

#define LED_1           0x10
#define LED_2           0x08
#define LED_B           0x04
#define LED_R           0x02
#define LED_G           0x01
#define LED_MASK        0x1F


ledsw::ledsw(uint8_t ser, uint8_t srclk, uint8_t rclk, uint8_t srclr, uint8_t sw) {
    this->pin_ser = ser;
    this->pin_srclk = srclk;
    this->pin_rclk = rclk;
    this->pin_srclr = srclr;
    this->pin_sw = sw;
}

void ledsw::begin() {
    pinMode(this->pin_ser, OUTPUT);
    pinMode(this->pin_srclk, OUTPUT);
    pinMode(this->pin_rclk, OUTPUT);
    pinMode(this->pin_srclr, OUTPUT);
    pinMode(this->pin_sw, INPUT);

    digitalWrite(this->pin_srclr, HIGH); // software enable the 595

    digitalWrite(this->pin_rclk, LOW);
    set_bit(&this->_data.raw, BUTTON_MASK);
    write();
}

void ledsw::write() {
  shiftOut(this->pin_ser, this->pin_srclk, LSBFIRST, this->_data.raw);
  digitalWrite(this->pin_rclk, HIGH);
  digitalWrite(this->pin_ser, LOW);
  digitalWrite(this->pin_rclk, LOW);
}

void ledsw::read_buttons() {
    // debounce the switch
    delay(6);

    // not actually a switch presss
    if (digitalRead(this->pin_sw) == LOW) {
        return;
    }

    this->pressed_button = 0;

    // for each switch, test to see if it is pressed.
    for (int i = 0; i < BUTTON_COUNT; i++) {
        clear_bit(&this->_data.raw, BUTTON_MASK);
        set_bit(&this->_data.raw, button_masks[i]);
        this->write();
        if (digitalRead(this->pin_sw) == HIGH) {
        this->pressed_button |= button_masks[i];
        }
    }
    set_bit(&this->_data.raw, BUTTON_MASK);   // restore switch pins to be all on
    this->write();

    Serial.print("pressed_button:");
    Serial.println(this->pressed_button, HEX);
}


void ledsw::lamp_test() {
    Serial.println("lamp test");
    red_led1_on();
    delay(100);
    red_led1_off();
    delay(100);

    red_led2_on();
    delay(100);
    red_led2_off();
    delay(100);

    blue_led_on();
    delay(100);
    blue_led_off();
    delay(100);

    red_led_on();
    delay(100);
    red_led_off();
    delay(100);

    green_led_on();
    delay(100);
    green_led_off();
    delay(100);
}

void ledsw::flash_red_leds() {
    red_led1_on();
    delay(100);
    red_led1_off();
    delay(100);

    red_led2_on();
    delay(100);
    red_led2_off();
    delay(100);
}
