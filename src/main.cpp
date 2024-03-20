#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <PS4Controller.h>  // https://github.com/aed3/PS4-esp32
#include <Wire.h>
#include <movingAvg.h>  // https://github.com/JChristensen/movingAvg

/*  Vairables Declerations and definition. */
// left wheel
#define IN1 5  // forward
#define IN2 4  // backward
#define ENA 19
// right wheel
#define IN3 18  // forward
#define IN4 2   // backward
#define ENB 23

#define speedRunningAvgWindowSize 25
#define controllerMAC "88:E9:FE:84:E6:E4"

// variables to be used in the moving avg instances
int R2value;
int L2value;
int currentL2avg;
int currentR2avg;
float distanceCM;
boolean isPressedCross;
boolean isPressedSquare;
boolean isPressedTriangle;
boolean isPressedCircle;
movingAvg r2avg(speedRunningAvgWindowSize);
movingAvg l2avg(speedRunningAvgWindowSize);

/* Functions pointer declaration for moving the left and right wheels.*/
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);

/**
 * This function uses a while loop to delay the function,
 * for the duration provided by the user.
 * @param duration Delay duration in millis (1000 millis == 1 second)
 */
void nonBlockingDelay(int duration) {
    unsigned long startTime = millis();
    while(millis() - startTime < duration)
        ;
}

/* Basic Movement functions are decleated below */

void forwardLeft(int speed) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, speed);
}

void forwardRight(int speed) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, speed);
}

void reverseLeft(int speed) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, speed);
}

void reverseRight(int speed) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, speed);
}

/*
A nudge animation.
Params:
- (int) iterations: number of animation iterations.
- (int) animationDuration: time for each iteration
*/
void nudgeForward(int iterations, int animationDuration) {
    int movementDuration = animationDuration / 2;
    for(int i = 0; i < iterations; i++) {
        unsigned long startTime = millis();
        while(millis() - startTime < movementDuration) {
            forwardLeft(200);
            forwardRight(200);
        }
        nonBlockingDelay(500);
        startTime = millis();
        while(millis() - startTime < movementDuration) {
            reverseLeft(250);
            reverseRight(250);
        }
    }
}

/*
 * The robot will spin clockwise until circle is pressed again.
 * It will then immediatly stop.
 */
void spinClockwise() {
    nonBlockingDelay(100);  // Button press buffer
    while(PS4.isConnected()) {
        forwardLeft(250);
        reverseRight(250);
        nonBlockingDelay(100);
        if(PS4.Cross()) break;
    }

    unsigned long startTime = millis();
    int brakeDuration = 50;
    while(millis() - startTime < brakeDuration) {
        forwardRight(250);
        reverseLeft(250);
    }
}

/**
 * The robot will spin counter-clockwise until square is pressed again.
 * It will then immediatly stop.
 **/
void spinCounterClockwise() {
    nonBlockingDelay(100);  // Button press buffer
    while(PS4.isConnected()) {
        forwardRight(250);
        reverseLeft(250);
        nonBlockingDelay(100);
        if(PS4.Square()) break;
    }

    unsigned long startTime = millis();
    int brakeDuration = 50;
    while(millis() - startTime < brakeDuration) {
        reverseRight(250);
        forwardLeft(250);
    }
}

/**
 * @brief Initializes the setup for the robot platform.
 *
 * This function sets up the serial communication, PS4 controller, motor
 * controller pins, moving average instance.
 */
void setup() {
    Serial.begin(
        115200);  // initializes serial communication at a baud rate of 115200
    PS4.begin(controllerMAC);

    // Set the pin modes for the motor controller pins
    // left wheel
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(ENA, OUTPUT);
    // right wheel
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENB, OUTPUT);

    // initialize the moving average instance declared at the top
    l2avg.begin();
    r2avg.begin();
}

/**
 * This function continuously checks for PS4 controller input and performs
 * corresponding actions. It determines the movement of the left and right
 * wheels based on the controller's analog triggers. It also handles additional
 * animations
 *
 * The core flow of the functions is
 * Read value from controller -> Update the moving avg instance -> Call the
 * functions with the new avg
 */
void loop() {
    if(PS4.isConnected()) {
        moveLeftWheel = PS4.R1() ? reverseLeft : forwardLeft;
        moveRightWheel = PS4.L1() ? reverseRight : forwardRight;

        if(PS4.L2()) {
            L2value = PS4.L2Value();
            currentL2avg = l2avg.reading(L2value);
            moveRightWheel(currentL2avg);
            Serial.printf(">L2:%d\n", L2value);
            Serial.printf(">L2avg:%d\n", currentL2avg);
        } else {
            currentL2avg = l2avg.reading(0);
            moveRightWheel(currentL2avg);
            Serial.printf(">oL2:%d\n", L2value);
            Serial.printf(">oL2avg:%d\n", currentL2avg);
        }

        if(PS4.R2()) {
            R2value = PS4.R2Value();
            currentR2avg = r2avg.reading(R2value);
            moveLeftWheel(currentR2avg);
            Serial.printf(">R2:%d\n", R2value);
            Serial.printf(">R2avg:%d\n", currentR2avg);
        } else {
            currentR2avg = r2avg.reading(0);
            moveLeftWheel(currentR2avg);
            Serial.printf(">oR2:%d\n", R2value);
            Serial.printf(">oR2avg:%d\n", currentR2avg);
        }
        
        if(PS4.Cross() && !isPressedCross) {
            isPressedCross = true;
            nudgeForward(2, 2000);
        } else isPressedCross = false;

        if(PS4.Circle() && !isPressedCircle) {
            isPressedCircle = true;
            spinClockwise();
        } else isPressedCircle = false;

        if(PS4.Square() && !isPressedSquare) {
            isPressedSquare = true;
            spinCounterClockwise();
        } else isPressedSquare = false;
    }
}
