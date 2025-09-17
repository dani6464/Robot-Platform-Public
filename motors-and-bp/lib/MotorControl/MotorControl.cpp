#include "MotorControl.h"
#include "../../include/Config.h"

void forwardRight(int speed) {
    digitalWrite(RIGHT_DIR, HIGH); // Set direction to forward
    dacWrite(RIGHT_SPEED, speed); // Set speed (0-255)
}

void forwardLeft(int speed) {
    digitalWrite(LEFT_DIR, LOW); // Set direction to forward
    dacWrite(LEFT_SPEED, speed); // Set speed (0-255)
}

void reverseRight(int speed) {
    digitalWrite(RIGHT_DIR, LOW); // Set direction to reverse
    dacWrite(RIGHT_SPEED, speed); // Set speed (0-255)
}

void reverseLeft(int speed) {
    digitalWrite(LEFT_DIR, HIGH); // Set direction to reverse
    dacWrite(LEFT_SPEED, speed); // Set speed (0-255)
}

void brakeRight() {
    dacWrite(RIGHT_SPEED, 0); // Set speed to 0 to brake
    // For brushless motors with ZSX11H, setting speed to 0 will stop the motor
}

void brakeLeft() {
    dacWrite(LEFT_SPEED, 0); // Set speed to 0 to brake
    // For brushless motors with ZSX11H, setting speed to 0 will stop the motor
}
