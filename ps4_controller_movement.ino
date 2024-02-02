#include <PS4Controller.h>
#include <movingAvg.h>          // https://github.com/JChristensen/movingAvg
// left wheel
#define IN1 5  // forward
#define IN2 4  // backward
#define ENA 19

// right wheel
#define IN3 18  // forward
#define IN4 2   // backward
#define ENB 23


#define controllerMAC "88:E9:FE:84:E6:E4"

int R2value;
int L2value;
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);

movingAvg r2avg(25);
movingAvg l2avg(25);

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

void setup() {
  Serial.begin(115200);
  PS4.begin(controllerMAC);

  pinMode (IN1, OUTPUT);
  pinMode (IN2, OUTPUT);
  pinMode (ENA, OUTPUT);

  pinMode (IN3, OUTPUT);
  pinMode (IN4, OUTPUT);
  pinMode (ENB, OUTPUT);

  l2avg.begin();
  r2avg.begin();
}

void loop() {
    if (PS4.isConnected()) {

      moveLeftWheel = PS4.L1() ? reverseLeft : forwardLeft;
      moveRightWheel = PS4.R1() ? reverseRight : forwardRight;


      if (PS4.L2()) {
        L2value = PS4.L2Value();
        int currentL2avg = l2avg.reading(L2value);
        moveLeftWheel(currentL2avg);
        Serial.printf(">L2:%d\n", L2value);
        Serial.printf(">L2avg:%d\n", currentL2avg);
      } else {
        int currentL2avg = l2avg.reading(0);
        moveLeftWheel(currentL2avg);
        Serial.printf(">oL2:%d\n", L2value);
        Serial.printf(">oL2avg:%d\n", currentL2avg);
      }

      if (PS4.R2()) {
        R2value = PS4.R2Value();
        int currentR2avg = r2avg.reading(R2value);
        moveRightWheel(currentR2avg);
        Serial.printf(">R2:%d\n", R2value);
        Serial.printf(">R2avg:%d\n", currentR2avg);
      } else {
        int currentR2avg = r2avg.reading(0);
        moveRightWheel(currentR2avg);
        Serial.printf(">oR2:%d\n", R2value);
        Serial.printf(">oR2avg:%d\n", currentR2avg);
      }
    }
}

