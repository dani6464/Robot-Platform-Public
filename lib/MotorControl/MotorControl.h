#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>

// Right wheel
#define IN1 17  // backward
#define IN2 18  // forward
#define ENA 19
// Left wheel
#define IN3 4  // backward
#define IN4 5  // forward
#define ENB 23

void forwardRight(int speed);
void forwardLeft(int speed);
void reverseRight(int speed);
void reverseLeft(int speed);
void brakeRight();
void brakeLeft();

#endif
