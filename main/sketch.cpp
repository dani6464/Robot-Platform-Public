// SPDX-License-Identifier: Apache-2.0
// Copyright 2021 Ricardo Quesada
// http://retro.moe/unijoysticle2

#include "sdkconfig.h"

#include <Arduino.h>
#include <Bluepad32.h>
#include <Wire.h>
// #include <movingAvg.h>  // https://github.com/JChristensen/movingAvg

/*  Vairables Declerations and definition. */
// Right wheel
#define IN1 17  // backward
#define IN2 18  // forward
#define ENA 19
// Left wheel
#define IN3 4  // backward
#define IN4 5  // forward
#define ENB 23

#define speedRunningAvgWindowSize 25

// variables to be used in the moving avg instances
// int R2value;
// int L2value;
int currentL2avg;
int currentR2avg;
// movingAvg r2avg(speedRunningAvgWindowSize);
// movingAvg l2avg(speedRunningAvgWindowSize);

/* Functions pointer declaration for moving the left and right wheels.*/
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);

/* Basic Movement functions are declared below */

void forwardRight(int speed) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, speed);
}

void forwardLeft(int speed) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, speed);
}

void reverseRight(int speed) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, speed);
}

void reverseLeft(int speed) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, speed);
}

void brakeRight() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, LOW);
}

void brakeLeft() {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, LOW);
}

//
// README FIRST, README FIRST, README FIRST
//
// Bluepad32 has a built-in interactive console.
// By default, it is enabled (hey, this is a great feature!).
// But it is incompatible with Arduino "Serial" class.
//
// Instead of using, "Serial" you can use Bluepad32 "Console" class instead.
// It is somewhat similar to Serial but not exactly the same.
//
// Should you want to still use "Serial", you have to disable the Bluepad32's console
// from "sdkconfig.defaults" with:
//    CONFIG_BLUEPAD32_USB_CONSOLE_ENABLE=n

ControllerPtr myControllers[BP32_MAX_GAMEPADS];

// This callback gets called any time a new gamepad is connected.
// Up to 4 gamepads can be connected at the same time.
void onConnectedController(ControllerPtr ctl) {
    bool foundEmptySlot = false;
    for(int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if(myControllers[i] == nullptr) {
            Console.printf("CALLBACK: Controller is connected, index=%d\n", i);
            // Additionally, you can get certain gamepad properties like:
            // Model, VID, PID, BTAddr, flags, etc.
            ControllerProperties properties = ctl->getProperties();
            Console.printf("Controller model: %s, VID=0x%04x, PID=0x%04x\n", ctl->getModelName(), properties.vendor_id,
                           properties.product_id);
            myControllers[i] = ctl;
            foundEmptySlot = true;
            break;
        }
    }
    if(!foundEmptySlot) {
        Console.println("CALLBACK: Controller connected, but could not found empty slot");
    }
}

void onDisconnectedController(ControllerPtr ctl) {
    bool foundController = false;

    for(int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if(myControllers[i] == ctl) {
            Console.printf("CALLBACK: Controller disconnected from index=%d\n", i);
            myControllers[i] = nullptr;
            foundController = true;
            break;
        }
    }

    if(!foundController) {
        Console.println("CALLBACK: Controller disconnected, but not found in myControllers");
    }
}

void dumpGamepad(ControllerPtr ctl) {
    Console.printf(
        "idx=%d, dpad: 0x%02x, buttons: 0x%04x, axis L: %4d, %4d, axis R: %4d, %4d, brake: %4d, throttle: %4d, "
        "misc: 0x%02x, gyro x:%6d y:%6d z:%6d, accel x:%6d y:%6d z:%6d\n",
        ctl->index(),        // Controller Index
        ctl->dpad(),         // D-pad
        ctl->buttons(),      // bitmask of pressed buttons
        ctl->axisX(),        // (-511 - 512) left X Axis
        ctl->axisY(),        // (-511 - 512) left Y axis
        ctl->axisRX(),       // (-511 - 512) right X axis
        ctl->axisRY(),       // (-511 - 512) right Y axis
        ctl->brake(),        // (0 - 1023): brake button
        ctl->throttle(),     // (0 - 1023): throttle (AKA gas) button
        ctl->miscButtons(),  // bitmask of pressed "misc" buttons
        ctl->gyroX(),        // Gyro X
        ctl->gyroY(),        // Gyro Y
        ctl->gyroZ(),        // Gyro Z
        ctl->accelX(),       // Accelerometer X
        ctl->accelY(),       // Accelerometer Y
        ctl->accelZ()        // Accelerometer Z
    );
}

// Function to round to the nearest multiple of 10
int roundToNearestTen(int value) {
    return round(value / 10.0) * 10;
}

// Function to round to the nearest multiple of 25
int roundToNearest25(int value) {
    if(value <=25){
        return 0;
    }
    return round(value / 25.0) * 25;
}

void processGamepad(ControllerPtr ctl) {
    // There are different ways to query whether a button is pressed.
    // By query each button individually:
    //  a(), b(), x(), y(), l1(), etc...
    if(ctl->a()) {
        static int colorIdx = 0;
        // Some gamepads like DS4 and DualSense support changing the color LED.
        // It is possible to change it by calling:
        switch(colorIdx % 3) {
            case 0:
                // Red
                ctl->setColorLED(255, 0, 0);
                break;
            case 1:
                // Green
                ctl->setColorLED(0, 255, 0);
                break;
            case 2:
                // Blue
                ctl->setColorLED(0, 0, 255);
                break;
        }
        colorIdx++;
    }

    if(ctl->b()) {
        // Turn on the 4 LED. Each bit represents one LED.
        static int led = 0;
        led++;
        // Some gamepads like the DS3, DualSense, Nintendo Wii, Nintendo Switch
        // support changing the "Player LEDs": those 4 LEDs that usually indicate
        // the "gamepad seat".
        // It is possible to change them by calling:
        ctl->setPlayerLEDs(led & 0x0f);
    }

    if(ctl->x()) {
        // Some gamepads like DS3, DS4, DualSense, Switch, Xbox One S, Stadia support rumble.
        // It is possible to set it by calling:
        // Some controllers have two motors: "strong motor", "weak motor".
        // It is possible to control them independently.
        ctl->playDualRumble(0 /* delayedStartMs */, 250 /* durationMs */, 0x80 /* weakMagnitude */,
                            0x40 /* strongMagnitude */);
    }

    // Another way to query controller data is by getting the buttons() function.
    // See how the different "dump*" functions dump the Controller info.
    // dumpGamepad(ctl);

    // moveLeftWheel = ctl->r1() ? reverseLeft : forwardLeft;
    // moveRightWheel = ctl->l1() ? reverseRight : forwardRight;

    // int L2value = map(ctl->l2() ? ctl->brake() : 0, 0 ,1050, 0, 250) ;
    // currentL2avg = l2avg.reading(L2value);
    // Serial.println(currentL2avg);

    // let's use this as throtle
    int R2value = map(ctl->r2() ? ctl->throttle() : 0, 0, 1050, 0, 250);

    // currentR2avg = r2avg.reading(R2value);
    // moveRightWheel(R2value);

    // moveLeftWheel(L2value);

    int rX = roundToNearest25(ctl->axisRX());  // (-511 - 512) right X axis
    int rY = ctl->axisRY();                    // (-511 - 512) right Y axis

    float rightSpeedAlpha = abs(rY - rX) / 1024.0f;  // abs as speed is absolute
    float leftSpeedAlpha = abs(rY + rX) / 1024.0f;

    Console.printf("rY: %d\n", rY);
    Console.printf("rX: %d\n", rX);
    Console.println("R2Value");
    Console.println(R2value);
    Console.printf("rightAlpha: %.2f\n", rightSpeedAlpha);
    Console.printf("leftAlpha: %.2f\n", leftSpeedAlpha);

    int mapRightSpeed = R2value * rightSpeedAlpha;
    int mapLeftSpeed = R2value * leftSpeedAlpha;
    mapRightSpeed = map(mapRightSpeed, 0, 125, 0, 255);
    mapLeftSpeed = map(mapLeftSpeed, 0, 125, 0, 255);
    Console.println("rightSpeed");
    Console.println(mapRightSpeed);
    Console.println("leftSpeed");
    Console.println(mapLeftSpeed);

    moveLeftWheel = rY < 0 ? reverseLeft : forwardLeft;  // if Y negative then we are going backwards
    moveRightWheel = rY < 0 ? reverseRight : forwardRight;

    moveRightWheel(mapRightSpeed);

    moveLeftWheel(mapLeftSpeed);

    // See ArduinoController.h for all the available functions.
}

void processControllers() {
    for(auto myController : myControllers) {
        if(myController && myController->isConnected() && myController->hasData()) {
            if(myController->isGamepad()) {
                processGamepad(myController);
            } else {
                Console.printf("Unsupported controller\n");
            }
        }
    }
}

// Arduino setup function. Runs in CPU 1
void setup() {
    Console.printf("Firmware: %s\n", BP32.firmwareVersion());
    const uint8_t* addr = BP32.localBdAddress();
    Console.printf("BD Addr: %2X:%2X:%2X:%2X:%2X:%2X\n", addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);

    // Setup the Bluepad32 callbacks
    BP32.setup(&onConnectedController, &onDisconnectedController);

    // "forgetBluetoothKeys()" should be called when the user performs
    // a "device factory reset", or similar.
    // Calling "forgetBluetoothKeys" in setup() just as an example.
    // Forgetting Bluetooth keys prevents "paired" gamepads to reconnect.
    // But it might also fix some connection / re-connection issues.
    // BP32.forgetBluetoothKeys();

    // Enables mouse / touchpad support for gamepads that support them.
    // When enabled, controllers like DualSense and DualShock4 generate two connected devices:
    // - First one: the gamepad
    // - Second one, which is a "virtual device", is a mouse.
    // By default, it is disabled.
    BP32.enableVirtualDevice(false);

    // Enables the BLE Service in Bluepad32.
    // This service allows clients, like a mobile app, to setup and see the state of Bluepad32.
    // By default, it is disabled.
    BP32.enableBLEService(false);

    // Set the pin modes for the motor controller pins
    // left wheel
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(ENA, OUTPUT);
    // right wheel
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENB, OUTPUT);
}

// Arduino loop function. Runs in CPU 1.
void loop() {
    // This call fetches all the controllers' data.
    // Call this function in your main loop.
    bool dataUpdated = BP32.update();
    if(dataUpdated) {
        processControllers();
    }

    // The main loop must have some kind of "yield to lower priority task" event.
    // Otherwise, the watchdog will get triggered.
    // If your main loop doesn't have one, just add a simple `vTaskDelay(1)`.
    // Detailed info here:
    // https://stackoverflow.com/questions/66278271/task-watchdog-got-triggered-the-tasks-did-not-reset-the-watchdog-in-time

    //     vTaskDelay(1);
    delay(150);
}
