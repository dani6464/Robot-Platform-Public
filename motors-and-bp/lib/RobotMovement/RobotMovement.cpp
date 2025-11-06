#include "RobotMovement.h"

void nudgeForwardClean() {
    // Animation that works with smooth transitions
    // Longer delays allow gradual speed changes to complete

    // Forward sequence - accelerate
    for (int i = 0; i < 20; i++) {
        forwardLeft(210);
        forwardRight(210);
        delay(25);  // Allow smooth ramp-up
    }

    // Decelerate forward
    for (int i = 0; i < 10; i++) {
        forwardLeft(0);
        forwardRight(0);
        delay(25);  // Allow smooth ramp-down
    }

    delay(100);  // Pause

    // Reverse sequence - accelerate
    for (int i = 0; i < 20; i++) {
        reverseLeft(210);
        reverseRight(210);
        delay(25);  // Allow smooth ramp-up and direction change
    }

    // Decelerate reverse
    for (int i = 0; i < 10; i++) {
        reverseLeft(0);
        reverseRight(0);
        delay(25);  // Allow smooth ramp-down
    }

    delay(100);  // Final pause
}
