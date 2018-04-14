
#include "elliot_clock.h"

#include <Arduino.h>

#define PIN_595_SER     2
#define PIN_595_SRCLK   3
#define PIN_595_RCLK    4
#define PIN_595_SRCLR   8
#define PIN_SW_IN       10

#define PIN_DISPLAY_DIO 5
#define PIN_DISPLAY_CLK 6

#define PIN_BUZZER      9




elliot_clock::elliot_clock() {

}

void elliot_clock::begin() {
    led_sw = new ledsw(PIN_595_SER, PIN_595_SRCLK, PIN_595_RCLK, PIN_595_SRCLR, PIN_SW_IN);
    led_sw->begin();

    arduino_led = new ArduinoLED();
    buzzer = new PiezoBuzzer(PIN_BUZZER);
    rtc    = new RTC_DS1307();
    rtc->begin();

    digits = new TM1637Display(PIN_DISPLAY_CLK, PIN_DISPLAY_DIO);
    digits->setBrightness(0x0a);
}