# Simple clock module for a 3D printed analog clock

This is a repurposed module originally built in 2017
using modules and discrete components I had in stock.

![clock and module](./doc/IMG_1349.JPG)

![front](./doc/IMG_1347.JPG)

![back](./doc/IMG_1348.JPG)

## Modules

- DS1307 RTC
  - Hardware: <https://www.adafruit.com/product/264>
  - Arduino Library: <https://github.com/adafruit/RTClib>
- Arduino Pro Mini
  - Hardware: from AliExpress. It was supposed to be a 3.3v 8MHz. But it is really just the AT328P with an 8 MHz oscillator. Lame.
- Discrete pushbutton switches behind a 74HC595 that also drives LEDs
- A RGB LED. I guess I got one of these from somewhere and thought it would be fun to build it into something.
  The one I have is a surface mount package but I put it onto a DIP socket with dead bug wiring and glue gun.
- A Piezzo buzzer.

![schematic](./doc/20260904_121353.png)

This was around the time where I was creative to use a singel 74HC595 to control LEDs and also read in switches.

The hardware has been updated to use hardware pin interrupt and SPI peripherals.

At the time I did not know about the dedicated hardware interrupt pin in the AVR processors, so I just connected the `SW_IN` to a random pin
and then used a software pin interrupt library. This was clunky and unresponsive feeling compared to using the hardware pin interrupt.

I also just attached a shift register where ever and did the software bit banging.

## Software features

New as well, the software development has been updated to use PlatformIO. This provides a convenient way to switch profiles.

For example, I can create several test sketches that share the same common library components and have them run in the same location here.
Not needing to switch projects or duplicate the code, or have to manage a local library project.

The main purpose of the hardware now is to provide a sequence of pulses to the stepper motor that drives the gear on the second hand.
And then with more gears drives the other hands.

I wanted to have two buttons to set the time:

- A button to push to cause the second hand to move forward faster than usual.
- A button to push to cause the second hand to move backwards quickly.

This was readily achievable with the existing hardware. I now use the two red LEDs to indicate the state (in fast forward or fast reverse).

I found that pressing and holding a button to be tedious so the buttons now operate statefully. Pressing a button turns on the mode.
Pressing the button again or pressing a different button turns off the mode.
Pressing the third button just turns off the modes.

We make use of the real time clock to read the current time. This is used to compute how much time has elapsed since we last moved the motor.

- When we combine this with how many steps are required to do a rotation we can handle the number of steps that are required right now to keep the hands moving in proper time.

I made use of the buzzer. The clock makes a fake tick tock ticking sound and plays a chime at every hour, only if the time of day is between 8 am and 9 pm.

Some help was provided by Google Gemini to debug and write the software pieces.

### Upgrades

Following the first boot up:

- Added a simple serial terminal menus. When connecting a USB-to-serial cable to the programming pins on the Ardino pro mini we can now see this menu:
  ![serial menu](./doc/serial_menu.png)

  This lets us set the time, date, and up to 5 alarms.

  Each alarm can be set for weekdays, weekend, every day and can then be enabled / disabled. Alarm settings are stored in the EEPROM so persist firmware and power cycles.

- While adding an alarm tone, upgraded the hourly chime to be the Westminister chime and then beep once for every hour (up to 12 hours)

## Printed Clock Chassis

I thought I had this in a Git repo in the CAD area of my Git server, but it was just a local folder for half a hear. Since it did not have a home I just ended up stuffing it here.

The printed clock had two main versions.

- [V1](./chassis/v1/README.md): Used thicker gears. Target a BBC Micro:Bit or Arduino UNO.
  Something easy and fun for the kids to play with and take apart and put back together.
  The clock chassis was very deep. Its face was large enough to be useful but small enough to not facilitate mounting it into a case.
  The main activity of this version was discovering a good way to handle concentric shafts. We evolved an approach using bearings, a plate per gear set, and lots of parameters for sizes of everything. It functioned and was visually fun to look at it operating, but it was not very practical as a clock.

- [V2](./chassis/v2/README.md): Using thinner gears and different motor orientation to achieve a thinner profile.
  Something that can be hung on a wall. Using a minimal small dedicated controller circuit.

## Ideas for future enhancements

The printed clock hardware does not have sensors to provide feedback tha the hands are actually moving. We have no way of knowing what position the hands are currently in. If we lose power for a bit we need to use the buttons to adjust the time.

I was thinking some way to access it and set alarms might be neat. But then this is probably a radio device, or buttons, or a small display.

Adding a light sensor and some auto dimming lighting might be neat.

But this was supposed to be a simple 3D printed analog clock. And it was. It is. We achieved the goal. For now I am just calling this project done for now.
