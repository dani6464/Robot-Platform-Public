# Robot Platform

## Hardware Configuration & Pins

The hardware pin configuration for the motors is defined in the `motors-and-bp/include/Config.h` file.

### Current Default Pins
- **Right Motor:** Speed control on Pin `19`, Direction control on Pin `5`
- **Left Motor:** Speed control on Pin `25`, Direction control on Pin `32`

> **Note:** The current pins used for the motor drivers are completely optional and configurable. If you wire the robot differently or need to use different GPIO pins on the ESP32, you can easily change them by editing the `#define` values inside `motors-and-bp/include/Config.h`.
