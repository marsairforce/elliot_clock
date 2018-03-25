
#include "arduino_pro_mini.h"

#include <Arduino.h>

void led_on() {
  digitalWrite(PIN_LED, HIGH);
}

void led_off() {
  digitalWrite(PIN_LED, LOW);
}
