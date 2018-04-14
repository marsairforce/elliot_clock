
#include "elliot_clock.h"


  // For the switch on the rotary encoder https://github.com/NicoHood/PinChangeInterrupt
#include "PinChangeInterrupt.h"

elliot_clock c;

void read_buttons() {
  c.led_sw->read_buttons();
}

void setup() {
  Serial.begin(9600);
  c.begin();

  c.led_sw->lamp_test();
  attachPinChangeInterrupt(digitalPinToPinChangeInterrupt(c.led_sw->get_pin_sw()), read_buttons, RISING);
}



void handle_buttons() {
  int p = c.led_sw->get_pressed_button();
  if (p > 0) {
    if (p & SW_1) {
      c.led_sw->toggle_led_blue();
    }
    if (p & SW_2) {
      c.led_sw->toggle_led_red();
    }
    if (p & SW_3) {
      c.led_sw->toggle_led_green();
    }
    c.buzzer->clickSound();
    c.led_sw->clear_pressed_button();
  }
}

DateTime currentTime;
void read_time() {
  currentTime = c.rtc->now();
  int h = currentTime.hour();
  int m = currentTime.minute();
  int s = currentTime.second();
  int value = (h * 100) + m;
  int dots = (s % 2 == 0) ? 0x40: 0x00;
  c.digits->showNumberDecEx(value, dots, true);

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



