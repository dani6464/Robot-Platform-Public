#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <PS4Controller.h> // https://github.com/aed3/PS4-esp32
#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <movingAvg.h> // https://github.com/JChristensen/movingAvg

/*  Vairables Declerations and definition. */
// left wheel
#define IN1 5 // forward
#define IN2 4 // backward
#define ENA 19
// right wheel
#define IN3 18 // forward
#define IN4 2  // backward
#define ENB 23

#define speedRunningAvgWindowSize 25

#define sensor 12 // distance sensor

#define controllerMAC "88:E9:FE:84:E6:E4" // controller mac address

// variables to be used in the moving avg instances
int R2value;
int L2value;
int currentL2avg;
int currentR2avg;
float distanceCM;
unsigned long startTime;

/**
 * Functions pointer declaration for moving the left and right wheels.
 *
 * @param int The value to be passed to the function for moving the left/right
 * wheel.
 */
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);
void sendData(void *pvParameters);
void runRobot(void *pvParameters);

Adafruit_MPU6050 mpu; // Create an instance of the MPU models 6050

// Create instances of moving avg , averaging the most recent 25 values at a
// time
movingAvg r2avg(speedRunningAvgWindowSize);
movingAvg l2avg(speedRunningAvgWindowSize);

TaskHandle_t RunLoop;
TaskHandle_t SendData;

/* WiFi broadcast */
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55,
                              0x24, 0xB0, 0x0C}; // 94:B5:55:24:B0:0C
typedef struct struct_message {
  float accX;
  float accY;
  float accZ;
  float gyroX;
  float gyroY;
  float gyroZ;
  float temp;
} struct_message;
struct_message myData;
esp_now_peer_info_t peerInfo;

/**
 * Callback function, called when data is sent using ESP-NOW.
 *
 * @param mac_addr The MAC address of the recipient device.
 * @param status The status of the data send operation.
 *               Possible values are ESP_NOW_SEND_SUCCESS and ESP_NOW_SEND_FAIL.
 */
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success"
                                                : "Delivery Fail");
}

/**
 * Retrieves the MPU sensor values and stores them in the myData structure.
 * @note This function assumes that the MPU sensor has been initialized and is
 * ready to be read.
 */
void getMPUvalues() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Serial.print("Acceleration X: ");
  Serial.print(a.acceleration.x);
  myData.accX = a.acceleration.x;

  Serial.print(", Y: ");
  Serial.print(a.acceleration.y);
  myData.accY = a.acceleration.y;

  Serial.print(", Z: ");
  Serial.print(a.acceleration.z);
  myData.accZ = a.acceleration.z;
  Serial.println(" m/s^2");

  Serial.print("Rotation X: ");
  Serial.print(g.gyro.x);
  myData.gyroX = g.gyro.x;

  Serial.print(", Y: ");
  Serial.print(g.gyro.y);
  myData.gyroY = g.gyro.y;

  Serial.print(", Z: ");
  Serial.print(g.gyro.z);
  myData.gyroZ = g.gyro.z;
  Serial.println(" rad/s");

  Serial.print("Temperature: ");
  Serial.print(temp.temperature);
  myData.temp = temp.temperature;
  Serial.println(" degC");
}

float getProximitySensorValues() {
  float volts =
      analogRead(sensor) * 0.0008056640625; // value from sensor * (3.3/4096)
  int distance_cm = 29.988 * pow(volts, -1.173);
  nonBlockingDelay(2000);
  Serial.println(distance_cm);
  return distance_cm;
}

/**
 * Basic Movement functions are decleated below
 * @param speed
 */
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
  for (int i = 0; i < iterations; i++) {
    startTime = millis();
    while (millis() - startTime < movementDuration) {
      forwardLeft(200);
      forwardRight(200);
    }
    nonBlockingDelay(500);
    startTime = millis();
    while (millis() - startTime < movementDuration) {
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
  nonBlockingDelay(100); // Button press buffer
  while (PS4.isConnected()) {
    forwardRight(250);
    reverseLeft(250);
    nonBlockingDelay(100);
    if (PS4.Circle())
      break;
  }

  unsigned long startTime = millis();
  int brakeDuration = 50;
  while (millis() - startTime < brakeDuration) {
    reverseRight(250);
    forwardLeft(250);
  }
}

/**
 * The robot will spin counter-clockwise until square is pressed again.
 * It will then immediatly stop.
 **/
void spinCounterClockwise() {
  nonBlockingDelay(100); // Button press buffer
  while (PS4.isConnected()) {
    forwardLeft(250);
    reverseRight(250);
    nonBlockingDelay(100);
    if (PS4.Square())
      break;
  }

  unsigned long startTime = millis();
  int brakeDuration = 50;
  while (millis() - startTime < brakeDuration) {
    forwardRight(250);
    reverseLeft(250);
  }
}

/**
 * This function uses a while loop to delay the function,
 * for the duration provided by the user.
 * @param duration Delay duration in millis (1000 millis == 1 second)
*/
void nonBlockingDelay(int duration) {
  unsigned long startTime = millis();
  while (millis() - startTime < duration)
    ;
}

/**
 * @brief Initializes the setup for the robot platform.
 *
 * This function sets up the serial communication, PS4 controller, motor
 * controller pins, moving average instance, MPU ranges and bandwidth, Wi-Fi
 * mode, ESP-NOW protocol, and creates tasks for running the robot and sending
 * data.
 */
void setup() {
  Serial.begin(
      115200); // initializes serial communication at a baud rate of 115200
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

  // Set the MPU ranges and bandwidth
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // initlaize esp now protocol and print to console initliaztation error if
  // fails
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register the "OnDataSent" function that will be called when the data is
  // sent
  esp_now_register_send_cb(OnDataSent);

  // Copy the broadcast address to the peer address
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);

  // Set the peer's channel to 0 and turn off encryption
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  // Add the peer
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }

  // Create the runRobot task and pin it to core 0
  xTaskCreatePinnedToCore(runRobot,  // Function to implement the task
                          "RunLoop", // Name of the task
                          10000,     // Stack size in words
                          NULL,      // Task input parameter
                          0,         // Priority of the task
                          &RunLoop,  // Task handle
                          0);        // Core where the task should run

  // Create the sendData task and pin it to core 1
  xTaskCreatePinnedToCore(sendData, "SendData", 10000, NULL, 3, &SendData, 1);
}

/**
 * This function runs on a separate task and sends data using ESP-NOW protocol.
 * It retrieves MPU values and sends them to the specified broadcast address of
 * the peer .
 *
 * @param pvParameters Pointer to task parameters (not used in this function).
 */
void sendData(void *pvParameters) {
  for (;;) {
    getMPUvalues();
    esp_err_t result =
        esp_now_send(broadcastAddress, (uint8_t *)&myData, sizeof(myData));
    if (result == ESP_OK) {
      Serial.println("Sent with success");
    } else {
      Serial.println("Error sending the data");
    }
    nonBlockingDelay(100);
  }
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
 *
 * @param pvParameters Pointer to the parameters passed to the function (not
 * used in this case).
 */
void runRobot(void *pvParameters) {
  for (;;) {
    if (PS4.isConnected()) {
      // Define which of the functions are to be sent to the move left/right
      // wheel functions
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
      if (PS4.Cross()) {
        nudgeForward(2, 2000);
      }

      if (PS4.Circle()) {
        spinClockwise();
      }

      if (PS4.Square()) {
        spinCounterClockwise();
      }
    }
    // distanceCM = getProximitySensorValues();
  }
}

void loop() {}
