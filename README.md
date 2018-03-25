# Simple clock for Elliot
Built using modules and discrete components I had in stock.

<img src="doc/IMG_2885.JPG" width="300"/><img src="doc/IMG_2886.JPG" width="300"/>

# Modules
* TM1637 display
 * Hardware: https://store.qkits.com/4-digit-7-segment-led-display-with-colon.html
 * Arduino Library: http://playground.arduino.cc/Main/TM1637
* DS1307 RTC
 * Hardware: https://www.adafruit.com/product/264
 * Arduino Library: https://github.com/adafruit/RTClib
* Arduino Pro Mini
 * Hardware: from ali express. It was supposed to be a 3.3v 8MHz guy. But it is really just the AT328P with an 8 MHz oscillator. Lame.

# Software features

Clock mode: read the RTC, display current time on the digits.
