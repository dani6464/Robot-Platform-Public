// SPDX-License-Identifier: Apache-2.0
// Copyright 2021 Ricardo Quesada
// http://retro.moe/unijoysticle2

#include "sdkconfig.h"

#include <Arduino.h>
#include <Bluepad32.h>
#include <Wire.h>

/*  Vairables Declerations and definition. */
// Right wheel
#define IN1 17  // backward
#define IN2 18  // forward
#define ENA 19
// Left wheel
#define IN3 4  // backward
#define IN4 5  // forward
#define ENB 23

#define JOYSTICK 1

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





/**
 * Moves the robot forward in three stages, then backward in three stages, with brief stops in between.
 */
void nudgeForwardClean() {
    // Define the durations and speeds
    unsigned long duration = 150; // Set your thirdDuration in milliseconds
    int speed1 = 210;
    int speed2 = 140;
    int speed3 = 60;
    int delayTime = 200;

    // Move forward in three stages
    forwardLeft(speed1);
    forwardRight(speed1);
    delay(duration);

    forwardLeft(speed2);
    forwardRight(speed2);
    delay(duration);

    forwardLeft(speed3);
    forwardRight(speed3);
    delay(duration);

    // Stop briefly
    forwardLeft(0);
    forwardRight(0);
    delay(delayTime);

    // Move backward in three stages
    reverseLeft(speed1);
    reverseRight(speed1);
    delay(duration);

    reverseLeft(speed2);
    reverseRight(speed2);
    delay(duration);

    reverseLeft(speed3);
    reverseRight(speed3);
    delay(duration);

    // Stop briefly
    reverseLeft(0);
    reverseRight(0);
    delay(delayTime);
    
}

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

int roundToNearestTen(int value) {
    if(value < 9 )
    { 
        return 0;
    }
    return round(value / 10.0) * 10;
}

void processGamepad(ControllerPtr ctl) {
    // FOLLOWING CODE USES TRIGGERS TO DRIVE
    #ifndef JOYSTICK

        moveLeftWheel = ctl->r1() ? reverseLeft : forwardLeft;
        moveRightWheel = ctl->l1() ? reverseRight : forwardRight;

        int L2value = map(ctl->l2() ? ctl->brake() : 0, 0 ,1050, 0, 250) ;

        int R2value = map(ctl->r2() ? ctl->throttle() : 0, 0, 1050, 0, 250);

        moveRightWheel(R2value);

        moveLeftWheel(L2value);

    #endif

    #ifdef JOYSTICK
        int dirtyX = ctl->axisX();
        int sensiTrash = 20;
        int cleanX = dirtyX;
        if(dirtyX < sensiTrash && dirtyX > (-1*sensiTrash)){
            // need to clean x
            cleanX = 0;
        }

        int R2value = map(ctl->r2() ? ctl->throttle() : 0, 0, 1050, 0, 250);
        int L2value = map(ctl->l2() ? ctl->brake() : 0, 0 ,1050, 0, 250) ;

        int movingFwd = (R2value==0) ? 0 : 1;
        int movingBack = (L2value==0) ? 0 : 1;

        // Calculate differential speeds
        int turnFactor = map(cleanX, -512, 512, -255, 255);
        int speedRight = constrain(R2value + turnFactor, 50, 250) * movingFwd;
        int speedLeft = constrain(R2value - turnFactor, 50, 250) * movingFwd;
        int speedRightBack = constrain(L2value + turnFactor, 50, 250) * movingBack;
        int speedLeftBack = constrain(L2value - turnFactor, 50, 250) * movingBack;
        int shouldForward = R2value > L2value;


        Console.printf("lX:%d \n", cleanX);
        Console.printf("shouldForward:%d \n", shouldForward);
        Console.printf("movingBack:%d \n", movingBack);
        Console.printf("movingFwd:%d \n", movingFwd);
        Console.printf("R2Value:%d \n", R2value);
        Console.printf("speedLeft:%d \n", speedLeft);
        Console.printf("speedRight:%d \n", speedRight);
       if (shouldForward && movingFwd) {
        forwardRight(speedRight);
        forwardLeft(speedLeft);   
        }
        else if(movingBack){
        reverseRight(speedRightBack);
        reverseLeft(speedLeftBack);
        } else {
        forwardRight(0);
        forwardLeft(0);  
        }
        if (ctl->dpad() == 1) {
            nudgeForwardClean();  
        }
           
        

    #endif
            // (-511 - 512) right Y axis

    // float rightSpeedAlpha = abs(rY - rX) / 1024.0f;  // abs as speed is absolute
    // float leftSpeedAlpha = abs(rY + rX) / 1024.0f;

    // Console.printf("rY: %d\n", rY);
    // Console.printf("rX: %d\n", rX);
    // Console.println("R2Value");
    // Console.println(R2value);
    // Console.printf("rightAlpha: %.2f\n", rightSpeedAlpha);
    // Console.printf("leftAlpha: %.2f\n", leftSpeedAlpha);

    // int mapRightSpeed = R2value * rightSpeedAlpha;
    // int mapLeftSpeed = R2value * leftSpeedAlpha;
    // mapRightSpeed = map(mapRightSpeed, 0, 125, 0, 255);
    // mapLeftSpeed = map(mapLeftSpeed, 0, 125, 0, 255);
    // Console.println("rightSpeed");
    // Console.println(mapRightSpeed);
    // Console.println("leftSpeed");
    // Console.println(mapLeftSpeed);

    // moveLeftWheel = rY < 0 ? reverseLeft : forwardLeft;  // if Y negative then we are going backwards
    // moveRightWheel = rY < 0 ? reverseRight : forwardRight;

    // moveRightWheel(mapRightSpeed);

    // moveLeftWheel(mapLeftSpeed);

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

    // vTaskDelay(1);
    delay(25);
}
