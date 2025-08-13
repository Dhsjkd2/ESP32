# Team I4C

This is the main microcontroller firmware for Team I4C, a robocup soccer open team based in Oceania. It is written in C.


## Setup

Once you clone the code, use the following configurations with ```idf.py menuconfig```

1. Set SPI flash mode to QIO
2. Set FreeRTOS tick rate to 128Hz
3. Set flash speed to 80MHz

## Control board setup

1. Set the usb-c port to host mode
