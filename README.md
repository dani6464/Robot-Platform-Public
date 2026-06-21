# Robot Platform

## Overview
This project provides the core software platform for operating the robot using an ESP32. It handles motor control (including speed, direction, and smooth deceleration), sensory inputs, and remote controller integration (via Bluepad32) to reliably drive and steer the robot.

## Getting Started

To start using this project and run it on your robot:
1. Open the `motors-and-bp` folder in your IDE (such as VSCode with the PlatformIO extension).
2. Connect your ESP32 board to your computer.
3. Build and flash (לצרוב) the project from the `motors-and-bp` folder directly onto your ESP32.

---

## Hardware Configuration & Pins

The hardware pin configuration for the motors is defined in the `motors-and-bp/include/Config.h` file.

### Current Default Pins
- **Right Motor:** Speed control on Pin `19`, Direction control on Pin `05`
- **Left Motor:** Speed control on Pin `25`, Direction control on Pin `32`

> [!IMPORTANT]
> The current pins used for the motor drivers are completely optional and configurable. If you wire the robot differently or need to use different GPIO pins on the ESP32, you can easily change them by editing the `#define` values inside **`motors-and-bp/include/Config.h`**.
