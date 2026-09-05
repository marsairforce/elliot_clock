# Changes

This started off as literally an "evening project".
Where for once went from idea to fully assembled and something
that you can plug into a 9V battery and show someone it works.

## 2026-09-04

- Update motor to turn off between ticks. Saves a bit of energy and motor does not get as hot.
- Option to mute ticks: press 3rd button. Uses green LED to show feedback we are in muted mode.
  When hourly chime occurs in muted mode, RED LED flashes.

## 2026-09-03

Salvage this module from the scrap. It was in the attic in a bit.
At some point I had liberated a kitchen container to place this into it. But it was not very functional.

I was going to use this now in the 3D printed gear clock to operate the stepper motor.
This is already overkill since this module has a hardware realtime clock but the gear clock chassis
has no mechanism to provide feedback for the position of the hands (yet).

But I wanted an arduino that had a couple of buttons on it so here we are.

- Remove the small LED display.
- Remove the regulator and power input jack.
- Update schematic in KiCad 10. Create new symbols for the RTC and USB breakout boards.
- Attach a USB C breakout board.
- Install header pin to attach stepper motor.
- Rewire the switch to use hardware interrupt pin; Discard the pin change interrupt software library.
- Rewire the 74HC595 to use the SPI peripheral pins.
- Convert to using PlatformIO. Come up with test sketches to validate the hardware bits still work.
- Improved software by breaking down components to classs in their own .h files.
- Add chasis (FreeCAD) design files for both iterations of the clock chassis.
  The first iteration contains PlatformIO code for Arduino UNO and BBC MicroBit.
- New clock firmware that uses the RTC to control number of steps to drive the motor, better time keeping than the simple sleep from V1 chassis sketches.
- Click sounds and hourly chime.

## 2018-03-24

- Solder modules onto a proto board.
- Draw a schematic in Kicad.
- Wire them up using point to point bodge wiring.
- Debug and test the hardware features with Arduino sketch.
- Create a simple sketch to read the RTC and display the current time.

Requires packaging, a case. Something to protect the flimbsy wiring on the back.
It has to be basically child proof.

So far liberated a plastic snap down lid lunch container. But the plasitc holes cut out for the buttons are sharp and britle feeling. The foggy reflective nature of the platic makes it hard to read the tiny digits.
