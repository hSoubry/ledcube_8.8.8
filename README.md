# LED Cube 8x8x8
My version of the popular 8 by 8 by 8 LED cube.
A lot of inspiration came from different Instructables and YouTube. Too many to link them all, but here are a few.
This video shows how to solder a LED cube: https://www.youtube.com/watch?v=mN5JWQUfrxY
The initial code was borrowed from https://www.instructables.com/Led-Cube-8x8x8 but heavily modified to run on an ESP32 and fit the new hardware.


# The hardware
The LEDs are driven by nine TPIC6B595 shift registers. I used these shift registers because they can sink more current, allowing for a brighter LED cube. 
Eight shift registers control the 64 cathodes, which are configured as columns. 
A ninth shift register is used to drive the P-channel MOSFETs to control the 8 layers.
A PCB was made with this circuit to directly fit on the LED cube with the LEDs spaced exactly 2 cm apart.

![Image of the PCB for the LED cube](images/pcb.png)

# Firmware
Most patterns are from [Led-Cube-8x8x8](https://www.instructables.com/Led-Cube-8x8x8) but were modified for the new hardware.
Using the ESP32 made it possible to implement an access point with a captive portal. On this portal you can:

- Select a pattern or enable automatic pattern changes
- Choose whether automatic pattern changes are sequential or random
- Change the speed of automatic pattern changes
- Set the brightness
- Change the text for patterns that use it

Selected settings are saved to non-volatile memory (NVM) and reloaded at startup.



