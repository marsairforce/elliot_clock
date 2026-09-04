# A 3D Printed Gear Clock

A first approach to build a gear clock with concentric shafts and gear drive.

![front](./doc/IMG_1272.JPG)

A simple stepper motor driver to move the 28BYJ motor in the clock.

![back](./doc/IMG_1263.JPG)

Supported miccrocontrollers:

- The BBC [Micro:Bit](https://www.amazon.ca/Freenove-BBC-Micro-Development-MicroPython/dp/B09YRC7DK4/ref=sr_1_8) v2
  Because this is the controller my kids have. This way they can tinker with programs to change the clock behavior.

- Arduino UNO

- ESP32

The physical pieces are in the `gear clock.FCStd` file here. They can be 3D printed using regular PETG settings.

## Schematic

```mermaid
graph LR
    A[Power Supply]
    B[5V regulator]
    C[3.3V regulator]
    D[Microbit]
    E[ULN2003 driver]
    F[Motor]

    A --> B
    A --> C
    B --> E
    C --> D
    D ==> E
    E ==> F
```

This motor came with a [ULN2003](https://www.ti.com/product/ULN2003A) driver board that has a connector to the wire attached to the motor.
This allows for us to quickly attach the motor to (4) digital IO pins on a micro controller.

Most of the work is in setting up the LM2596 DC to DC Buck Converters (voltage regulators). We require both 5V and 3.3V.
We set these by connecting a power supply and adjusting the variable resistor and measuring the output voltage.
Then applying some glue gun glue to hold the screw in place and then labelling the module for the voltage it has been set to.

For now two separate modules are required.

> If we get a USB-C connector and power this from USB we can remove the 5V regulator.

The ULN2003 driver board connects to the microbit using the [Edge Connector](https://www.amazon.ca/dp/B088CVDX32?ref=ppx_yo2ov_dt_b_fed_asin_title)

Because some of the IO pins are mapped to devices on the Micro:Bit we chose pins that are available on the edge connector.

Thus

| ULN2003 Pin | Micro:Bit Pin | Arduino UNO Pin |
|------------:|--------------:|----------------:|
| IN1 |  8 |   7 |
| IN2 | 12 |   8 |
| IN3 | 13 |   9 |
| IN4 | 15 |  10 |

> The Arduino mode remaps these Micro:Bit ports with a convention of multiply the port number by 10 and repeat the last digit.
>
>So in our code we get:
>
>    ```c
>    ## define IN1 88
>    ## define IN2 122
>    ## define IN3 133
>    ## define IN4 144
>    ```

|Item                        | Price (ea) | Quantity |
|-----------------------------|-----------:|---------:|
| LM2596 DC DC Buck Converter | $ 2.15     |        2 |
| Micro:Bit                   | $46.00     |        1 |
| Micro:Bit Edge Connector    | $14.39     |        1 |
| [28BYJ-48 Stepper motor](https://www.amazon.ca/Podazz-4-Phase-5-Line-Stepper-28BYJ-48/dp/B0DB1VWYRP/ref=sr_1_34) | $ 3.40 | 1 |
| [MR105 Bearings](https://www.amazon.ca/HiPicco-MR105-2RS-Bearings-Miniature-Pre-Lubricated/dp/B0C74XL9Y9/ref=sr_1_1_sspa) | $ 1.50 | 8 |
| [25mm M2 bolts](https://www.amazon.ca/iexcell-Thread-Stainless-Socket-Button/dp/B0DLKC9HGP/ref=sr_1_13) | $0.15 | 9 |
| [4mm M2 bolts](https://www.amazon.ca/M2x4mm-Thread-Button-Socket-100pcs/dp/B01B1OD83Y/ref=sr_1_4_sspa) | $0.14 | 2 |
| [M2 Heat-Set Threaded Inserts](https://www.amazon.ca/HANGLIFE-Heat-Set-Threaded-Printing-Components/dp/B0CS6XJSSL/ref=sr_1_1_sspa) | $ 0.11 | 11 |
| [2.5mm Steel balls](https://www.amazon.ca/HiPicco-2-5mm-Stainless-Precision-Balls%EF%BC%8C2-5mm/dp/B0DRNVN5H9/ref=sr_1_1_sspa) | $9.44 | |
| Black PETG | ||
| White PETG |||
| Grey PETG |||
