#include "MotorControl.h"
#include "../../include/Config.h"

// PWM channels for motor control
#define RIGHT_PWM_CHANNEL 0
#define LEFT_PWM_CHANNEL 1
#define PWM_FREQ 1000     // 1kHz PWM frequency
#define PWM_RESOLUTION 8  // 8-bit resolution (0-255)

// Smooth deceleration settings
#define DECEL_RATE 40  // Speed reduction per update (lower = smoother, higher = faster stop)

// Initialize PWM - call this from setup()
static bool pwm_initialized = false;

// Track current motor speeds for smooth transitions
static int currentRightSpeed = 0;
static int currentLeftSpeed = 0;
static bool currentRightDir = HIGH;  // HIGH = forward
static bool currentLeftDir = LOW;    // LOW = forward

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

// Helper function to smoothly transition motor speed
int smoothTransition(int current, int target, int rate) {
    if (current == target) {
        return target;
    } else if (current > target) {
        // Decelerating
        int newSpeed = current - rate;
        return (newSpeed < target) ? target : newSpeed;
    } else {
        // Accelerating - can be instant or smooth
        return target;  // Instant acceleration (change to gradual if needed)
    }
}

void forwardRight(int speed) {
    initMotorPWM();  // Ensure PWM is initialized

    // Apply speed limit (cut to quarter)
    int limitedSpeed = speed;
    if (limitedSpeed > 64) limitedSpeed = 64;

    bool newDir = HIGH;  // Forward direction

    // If changing direction while moving, gradually stop first, then change direction
    if (currentRightDir != newDir && currentRightSpeed > 0) {
        // Gradually decelerate before changing direction
        currentRightSpeed = smoothTransition(currentRightSpeed, 0, DECEL_RATE);
        if (currentRightSpeed == 0) {
            // Only change direction once fully stopped
            currentRightDir = newDir;
        }
    } else {
        // Same direction or already stopped - smooth transition
        currentRightSpeed = smoothTransition(currentRightSpeed, limitedSpeed, DECEL_RATE);
        currentRightDir = newDir;
    }

    digitalWrite(RIGHT_DIR, currentRightDir);
    ledcWrite(RIGHT_PWM_CHANNEL, currentRightSpeed);
}

void forwardLeft(int speed) {
    initMotorPWM();  // Ensure PWM is initialized

    // Apply speed limit (cut to quarter)
    int limitedSpeed = speed;
    if (limitedSpeed > 64) limitedSpeed = 64;

    bool newDir = LOW;  // Forward direction

    // If changing direction while moving, gradually stop first, then change direction
    if (currentLeftDir != newDir && currentLeftSpeed > 0) {
        // Gradually decelerate before changing direction
        currentLeftSpeed = smoothTransition(currentLeftSpeed, 0, DECEL_RATE);
        if (currentLeftSpeed == 0) {
            // Only change direction once fully stopped
            currentLeftDir = newDir;
        }
    } else {
        // Same direction or already stopped - smooth transition
        currentLeftSpeed = smoothTransition(currentLeftSpeed, limitedSpeed, DECEL_RATE);
        currentLeftDir = newDir;
    }

    digitalWrite(LEFT_DIR, currentLeftDir);
    ledcWrite(LEFT_PWM_CHANNEL, currentLeftSpeed);
}

void reverseRight(int speed) {
    initMotorPWM();  // Ensure PWM is initialized

    // Apply speed limit (cut to quarter)
    int limitedSpeed = speed;
    if (limitedSpeed > 64) limitedSpeed = 64;

    bool newDir = LOW;  // Reverse direction

    // If changing direction while moving, gradually stop first, then change direction
    if (currentRightDir != newDir && currentRightSpeed > 0) {
        // Gradually decelerate before changing direction
        currentRightSpeed = smoothTransition(currentRightSpeed, 0, DECEL_RATE);
        if (currentRightSpeed == 0) {
            // Only change direction once fully stopped
            currentRightDir = newDir;
        }
    } else {
        // Same direction or already stopped - smooth transition
        currentRightSpeed = smoothTransition(currentRightSpeed, limitedSpeed, DECEL_RATE);
        currentRightDir = newDir;
    }

    digitalWrite(RIGHT_DIR, currentRightDir);
    ledcWrite(RIGHT_PWM_CHANNEL, currentRightSpeed);
}

void reverseLeft(int speed) {
    initMotorPWM();  // Ensure PWM is initialized

    // Apply speed limit (cut to quarter)
    int limitedSpeed = speed;
    if (limitedSpeed > 64) limitedSpeed = 64;

    bool newDir = HIGH;  // Reverse direction

    // If changing direction while moving, gradually stop first, then change direction
    if (currentLeftDir != newDir && currentLeftSpeed > 0) {
        // Gradually decelerate before changing direction
        currentLeftSpeed = smoothTransition(currentLeftSpeed, 0, DECEL_RATE);
        if (currentLeftSpeed == 0) {
            // Only change direction once fully stopped
            currentLeftDir = newDir;
        }
    } else {
        // Same direction or already stopped - smooth transition
        currentLeftSpeed = smoothTransition(currentLeftSpeed, limitedSpeed, DECEL_RATE);
        currentLeftDir = newDir;
    }

    digitalWrite(LEFT_DIR, currentLeftDir);
    ledcWrite(LEFT_PWM_CHANNEL, currentLeftSpeed);
}

void brakeRight() {
    initMotorPWM();                   // Ensure PWM is initialized
    ledcWrite(RIGHT_PWM_CHANNEL, 0);  // Set PWM to 0% duty cycle
    // PWM signal continues at 0% duty, keeping the driver alive
}

void brakeLeft() {
    initMotorPWM();                  // Ensure PWM is initialized
    ledcWrite(LEFT_PWM_CHANNEL, 0);  // Set PWM to 0% duty cycle
    // PWM signal continues at 0% duty, keeping the driver alive
}
