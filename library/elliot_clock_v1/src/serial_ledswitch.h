#ifndef _serial_ledswitch_h_
#define _serial_ledswitch_h_

#include <inttypes.h>

// masks for 595 port pins (see schematic)
#define SW_1            0x80
#define SW_2            0x40
#define SW_3            0x20

/**
 * Combination of
 * - RGB LED
 * - 2 regular red LEDs
 * - 3 pushbutton switches
 */
struct ledsw {
  uint8_t pin_ser;
  uint8_t pin_srclk;
  uint8_t pin_rclk;
  uint8_t pin_srclr;
  uint8_t pin_sw;

  uint8_t pressed_button = 0;

  public:
    union {
      struct {
        uint8_t       led_g:1;
        uint8_t       led_r:1;
        uint8_t       led_b:1;
        uint8_t       led_2:1;
        uint8_t       led_1:1;
        uint8_t       btn_3:1;
        uint8_t       btn_2:1;
        uint8_t       btn_1:1;
      } field;
      uint8_t raw;
    } _data;
    void write();

  public:
    ledsw(uint8_t ser, uint8_t srclk, uint8_t rclk, uint8_t srclr, uint8_t sw);
    void begin();

    // this needs to be called by the interrupt handler to set the internal pressed button state
    void read_buttons();

    // this is called by our application to see which button(s) were pressed.
    uint8_t get_pressed_button() { return this->pressed_button; }

    // This needs to be called by our application after we have handled a pressed button(s) to reset the internal state.
    void clear_pressed_button() { this->pressed_button = 0; }

    uint8_t get_pin_sw() {
      return pin_sw;
    }

    void lamp_test();
    void flash_red_leds();

    void red_led1_on() {
      _data.field.led_1 = 1;
      write();
    }

    void red_led1_off() {
      _data.field.led_1 = 0;
      write();
    }

    void red_led2_on() {
      _data.field.led_2 = 1;
      write();
    }

    void red_led2_off() {
      _data.field.led_2 = 0;
      write();
    }

    void blue_led_on() {
      _data.field.led_b = 1;
      write();
    }

    void blue_led_off() {
      _data.field.led_b = 0;
      write();
    }

    void toggle_led_blue() {
      _data.field.led_b ^= 1;
      write();
    }

    void red_led_on() {
      _data.field.led_r = 1;
      write();
    }

    void red_led_off() {
      _data.field.led_r = 0;
      write();
    }

    void toggle_led_red() {
      _data.field.led_r ^= 1;
      write();
    }

    void green_led_on() {
      _data.field.led_g = 1;
      write();
    }

    void green_led_off() {
      _data.field.led_g = 0;
      write();
    }

    void toggle_led_green() {
      _data.field.led_g ^= 1;
      write();
    }
};

#endif

