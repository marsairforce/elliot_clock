# V2 printed gear clock

A thinner version with a bezel suitable for mounting on a wall.

![front](./doc/20260810_130715.png)
![back](./doc/20260810_130742.png)

This was an exercise in both

- Learning how to work with tighter tolerances for gear system
- Designing an electronics controller for a 3D printed thing.

## Controller Design Goals

- Simple USB c plug input for power (and updating firmware) Accessible from side of bezel.
- 2 buttons (one to make the hands spin forward faster, one to make the hands sping fast in reverse).
  This is how we set the time.
- A basic microcontroller to drive the ULN2003 transistor driver for the unipolar stepper motor.

Simplicity, small space, low power. No built-in real time clock. No measurement or sensor to know the position of the hands.

I did not want to have an Arduino uno and a mess of patch wires hanging around.

## Hardware and Firmware

It turns out, I already had one of these in my junk bin. in 2017 I created an "Elliot Clock", a simple Arduino Pro Mini with a 9V battery, RTC,
and small LED display with buttons and an RGB LED.

![original module](./doc/IMG_2885.JPG)

It was an activity to see what I could throw together in an evening with the stuff I had on hand.

I had placed it into a liberated plastic lunch container with a snap down lid. But it did not really see any use.
At the time I never set out to program it to be useful like a clock.
But it exactly matches the need here. Plus it feels good to up-cycle some of the stuff I have on hand instead of buying a new

Here it is with the LED display removed, the voltage regulator replaced with a USB C connector for power and some header pins to attach the motor driver module

![elliot clock module](./doc/IMG_1347.JPG)

Minimal rewiring, updated wires are black and green color here.

![back side](./doc/IMG_1348.JPG)

Most of the updates were

- At the time in 2017 I did not know the AVR had a dedicated hardware interrupt pin (D2).
  I just connected the switch to whatever pin and used a pin change interrupt library.
  This worked, but in software behin the scenes. It is basically wrapping a polling function, making the entire controller work harder or run slower.
- Also i just attached the 74HC595 to whatever pins, not knowing what the hardware SPI peripheral in the controller was for.
  This provides a more efficient and faster mechanism to drive the shift register.

The result is a much more responsive feeling buttons.

![schematic](./doc/20260904_121353.png)

I moved this into the elliot clock Git project because I already had it.
