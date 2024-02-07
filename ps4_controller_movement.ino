#include <PS4Controller.h>
#include <movingAvg.h>          // https://github.com/JChristensen/movingAvg
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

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
int currentL2avg;
int currentR2avg;
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);

Adafruit_MPU6050 mpu;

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

void getMPUvalues() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Serial.print("Acceleration X: ");
  Serial.print(a.acceleration.x);
  Serial.print(", Y: ");
  Serial.print(a.acceleration.y);
  Serial.print(", Z: ");
  Serial.print(a.acceleration.z);
  Serial.println(" m/s^2");

  Serial.print("Rotation X: ");
  Serial.print(g.gyro.x);
  Serial.print(", Y: ");
  Serial.print(g.gyro.y);
  Serial.print(", Z: ");
  Serial.print(g.gyro.z);
  Serial.println(" rad/s");

  Serial.print("Temperature: ");
  Serial.print(temp.temperature);
  Serial.println(" degC");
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

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void loop() {
  if (PS4.isConnected()) {
    moveLeftWheel = PS4.L1() ? reverseLeft : forwardLeft;
    moveRightWheel = PS4.R1() ? reverseRight : forwardRight;

    if (PS4.L2()) {
      L2value = PS4.L2Value();
      currentL2avg = l2avg.reading(L2value);
      moveLeftWheel(currentL2avg);
      Serial.printf(">L2:%d\n", L2value);
      Serial.printf(">L2avg:%d\n", currentL2avg);
    } else {
      currentL2avg = l2avg.reading(0);
      moveLeftWheel(currentL2avg);
      Serial.printf(">oL2:%d\n", L2value);
      Serial.printf(">oL2avg:%d\n", currentL2avg);
    }

    if (PS4.R2()) {
      R2value = PS4.R2Value();
      currentR2avg = r2avg.reading(R2value);
      moveRightWheel(currentR2avg);
      Serial.printf(">R2:%d\n", R2value);
      Serial.printf(">R2avg:%d\n", currentR2avg);
    } else {
      currentR2avg = r2avg.reading(0);
      moveRightWheel(currentR2avg);
      Serial.printf(">oR2:%d\n", R2value);
      Serial.printf(">oR2avg:%d\n", currentR2avg);
    }
  } 
}

