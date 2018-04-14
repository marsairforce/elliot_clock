
#include "serial_ledswitch.h"


#define PIN_595_SER     2
#define PIN_595_SRCLK   3
#define PIN_595_RCLK    4
#define PIN_595_SRCLR   8
#define PIN_SW_IN       10

ledsw *led_sw;

void setup() {
    Serial.begin(9600);
    Serial.println("Test leds");
    led_sw = new ledsw(PIN_595_SER, PIN_595_SRCLK, PIN_595_RCLK, PIN_595_SRCLR, PIN_SW_IN);
    led_sw->begin();
}

void loop() {
    led_sw->lamp_test();
    delay(200);
    led_sw->_data.raw=0xFF;
    led_sw->write();
    delay(200);
    led_sw->_data.raw=0x00;
    led_sw->write();
    
}

