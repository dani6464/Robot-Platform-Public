#include "MotorControl.h"
#include "../../include/Config.h"

// PWM channels for motor control
#define RIGHT_PWM_CHANNEL 0
#define LEFT_PWM_CHANNEL 1
#define PWM_FREQ 1000  // 1kHz PWM frequency
#define PWM_RESOLUTION 8  // 8-bit resolution (0-255)

// Initialize PWM - call this from setup()
static bool pwm_initialized = false;

void initMotorPWM() {
    if (!pwm_initialized) {
        // Setup PWM channels
        ledcSetup(RIGHT_PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
        ledcSetup(LEFT_PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);

        // Attach PWM channels to pins
        ledcAttachPin(RIGHT_SPEED, RIGHT_PWM_CHANNEL);
        ledcAttachPin(LEFT_SPEED, LEFT_PWM_CHANNEL);

        pwm_initialized = true;
    }
}

void forwardRight(int speed) {
    initMotorPWM();  // Ensure PWM is initialized
    digitalWrite(RIGHT_DIR, HIGH); // Set direction to forward
    ledcWrite(RIGHT_PWM_CHANNEL, speed); // Set PWM duty cycle (0-255)
}

void forwardLeft(int speed) {
    initMotorPWM();  // Ensure PWM is initialized
    digitalWrite(LEFT_DIR, LOW); // Set direction to forward
    ledcWrite(LEFT_PWM_CHANNEL, speed); // Set PWM duty cycle (0-255)
}

void reverseRight(int speed) {
    initMotorPWM();  // Ensure PWM is initialized
    digitalWrite(RIGHT_DIR, LOW); // Set direction to reverse
    ledcWrite(RIGHT_PWM_CHANNEL, speed); // Set PWM duty cycle (0-255)
}

void reverseLeft(int speed) {
    initMotorPWM();  // Ensure PWM is initialized
    digitalWrite(LEFT_DIR, HIGH); // Set direction to reverse
    ledcWrite(LEFT_PWM_CHANNEL, speed); // Set PWM duty cycle (0-255)
}

void brakeRight() {
    initMotorPWM();  // Ensure PWM is initialized
    ledcWrite(RIGHT_PWM_CHANNEL, 0); // Set PWM to 0% duty cycle
    // PWM signal continues at 0% duty, keeping the driver alive
}

void brakeLeft() {
    initMotorPWM();  // Ensure PWM is initialized
    ledcWrite(LEFT_PWM_CHANNEL, 0); // Set PWM to 0% duty cycle
    // PWM signal continues at 0% duty, keeping the driver alive
}
