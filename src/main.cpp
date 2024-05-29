#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
//#include <PS4Controller.h>  // https://github.com/aed3/PS4-esp32
#include <Wire.h>
#include <movingAvg.h>  // https://github.com/JChristensen/movingAvg

/*  Vairables Declerations and definition. */
// Right wheel
#define IN1 2  // backward
#define IN2 18 // forward 
#define ENA 19
// Left wheel
#define IN3 4  // backward
#define IN4 5  // forward
#define ENB 23

// Define the GPIO pins connected to the hall sensors
#define HALL_SENSOR_PIN_1 26
#define HALL_SENSOR_PIN_2 27

// Define variables to stroe the counts for each hall sensor
volatile unsigned long countHallSensor1 = 0; 
volatile unsigned long countHallSensor2 = 0; 

#define speedRunningAvgWindowSize 25
#define controllerMAC "6C:B1:33:99:C6:CF"

// variables to be used in the moving avg instances
int R2value;
int L2value;
int currentL2avg;
int currentR2avg;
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

/* Interrupt service routine (ISR) for hall sensor 1 */
void magnetDetector1(){
    countHallSensor1++;
}

/* Interrupt service routine (ISR) for hall sensor 2 */
void magnetDetector2(){
    countHallSensor2++;
}

/* Initialize hall sensors */
void initHallSensors(){
    pinMode(HALL_SENSOR_PIN_1, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_SENSOR_PIN_1), magnetDetector1, FALLING);

    pinMode(HALL_SENSOR_PIN_2, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_SENSOR_PIN_2), magnetDetector2, FALLING);
}

/* Get counts of hall sensors 1 and 2 */
unsigned long getCountHallSensor1(){
    return countHallSensor1;
}

unsigned long getCountHallSensor2(){
    return countHallSensor2;
}

/* Reset hall sensor counter*/
void resetHallSensorCounters(){
    countHallSensor1 = 0;   
    countHallSensor2 = 0;   
}

void printHallSensorsCount(){
    delay(1000); 
    Serial.print("Counts Sensor 1: ");
    Serial.println(getCountHallSensor1());
    Serial.print("Counts Sensor 2: ");
    Serial.println(getCountHallSensor2());
    resetHallSensorCounters(); // Reset counts after printing
}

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

/*
A nudge animation.
Params:
- (int) iterations: number of animation iterations.
- (int) animationDuration: time for each iteration
*/
void nudgeForward(int iterations, int animationDuration) {
    int movementDuration = animationDuration / 2;
    int thirdDuration = movementDuration / 3;
    unsigned long startTime;
    unsigned long currentTime;

    for (int i = 0; i < iterations; i++) {
        startTime = millis();
        currentTime = startTime;

        while (millis() - startTime < thirdDuration) {
            forwardLeft(130);
            forwardRight(130);
        }
        startTime += thirdDuration;

        while (millis() - startTime < thirdDuration) {
            forwardLeft(70);
            forwardRight(70);
        }
        startTime += thirdDuration;

        while (millis() - startTime < thirdDuration) {
            forwardLeft(30);
            forwardRight(30);
        }

        nonBlockingDelay(500);

        startTime = millis();
        while (millis() - startTime < thirdDuration) {
            reverseLeft(130);
            reverseRight(130);
        }
        startTime += thirdDuration;

        while (millis() - startTime < thirdDuration) {
            reverseLeft(70);
            reverseRight(70);
        }
        startTime += thirdDuration;

        while (millis() - startTime < thirdDuration) {
            reverseLeft(30);
            reverseRight(30);
        }

        nonBlockingDelay(500);
    }
}


/*
 * The robot will spin clockwise until circle is pressed again.
 * It will then immediatly stop.
 */
void spinClockwise() {
    nonBlockingDelay(100);  // Button press buffer
    
    while(PS4.isConnected()) {
        forwardLeft(120);
        reverseRight(120);
        nonBlockingDelay(100);
        if(PS4.Circle()) {
            break;
        }
    }

    unsigned long startTime = millis();
    int brakeDuration = 50;
    while(millis() - startTime < brakeDuration) {
        brakeLeft();
        brakeRight();
    }
    nonBlockingDelay(100);
}

/**
 * The robot will spin counter-clockwise until square is pressed again.
 * It will then immediatly stop.
 **/
void spinCounterClockwise() {
    nonBlockingDelay(100);  // Button press buffer
    
    while(PS4.isConnected()) {
        forwardRight(120);
        reverseLeft(120);
        nonBlockingDelay(100);
        if(PS4.Square()) {
            break;
        }
    }

    unsigned long startTime = millis();
    int brakeDuration = 50;
    while(millis() - startTime < brakeDuration) {
        brakeLeft();
        brakeRight();
    }
    nonBlockingDelay(100);
}

/**
 * @brief Initializes the setup for the robot platform.
 *
 * This function sets up the serial communication, PS4 controller, motor
 * controller pins, moving average instance.
 */
void setup() {
    Serial.begin(115200);  // initializes serial communication at a baud rate of 115200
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

    /* initialize hall sensors */
    initHallSensors();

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
        
        L2value = PS4.L2() ? PS4.L2Value() / 2 : 0;
        currentL2avg = l2avg.reading(L2value);
		Serial.println(currentL2avg);
        moveRightWheel(currentL2avg );

        R2value = PS4.R2() ? PS4.R2Value() / 2 : 0;
        currentR2avg = r2avg.reading(R2value);
        moveLeftWheel(currentR2avg );
        
        if(PS4.Cross()) {
            nudgeForward(2, 2000);
        }

        if(PS4.Circle()) {
            spinClockwise();
        }

        if(PS4.Square()) {
            spinCounterClockwise();
        }
    }
}
