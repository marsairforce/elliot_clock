# Changes
This started off as literally an "evening project". Where for once went from idea to fully assembled and something that you can plug into a 9V battery and show someone it works.

## 2018-03-24
* Solder modules onto a proto board.
* Draw a schematic in Kicad.
* Wire them up using point to point bodge wiring.
* Debug and test the hardware features with Arduino sketch.
* Create a simple sketch to read the RTC and display the current time.

Requires packaging, a case. Something to protect the flimbsy wiring on the back.
It has to be basically child proof.

I snipped off the power LED from the pro mini. Bloody thing is too bright. And burns 20mA of current alone (The entire module now uses only 20mA to just diplay the time on the digits).
