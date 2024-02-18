#include <PS4Controller.h> // https://github.com/aed3/PS4-esp32
#include <movingAvg.h>	   // https://github.com/JChristensen/movingAvg
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <esp_now.h>
#include <WiFi.h>

// left wheel
#define IN1 5 // forward
#define IN2 4 // backward
#define ENA 19

// right wheel
#define IN3 18 // forward
#define IN4 2  // backward
#define ENB 23

#define sensor 12 // distance sensor

#define controllerMAC "88:E9:FE:84:E6:E4"

int R2value;
int L2value;
int currentL2avg;
int currentR2avg;
float distanceCM;
unsigned long startTime;
void (*moveLeftWheel)(int);
void (*moveRightWheel)(int);
void sendData(void *pvParameters);
void runRobot(void *pvParameters);

Adafruit_MPU6050 mpu;

movingAvg r2avg(25);
movingAvg l2avg(25);

TaskHandle_t RunLoop;
TaskHandle_t SendData;

/* WiFi broadcast */
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x24, 0xB0, 0x0C}; // 94:B5:55:24:B0:0C
typedef struct struct_message
{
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

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
	Serial.print("\r\nLast Packet Send Status:\t");
	Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

/* Sensors */

void getMPUvalues()
{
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

float getProximitySensorValues()
{
	float volts = analogRead(sensor) * 0.0008056640625; // value from sensor * (3.3/4096)
	int distance_cm = 29.988 * pow(volts, -1.173);
	delay(2000);
	Serial.println(distance_cm);
	return distance_cm;
}

/* Movement and animations */

void forwardLeft(int speed)
{
	digitalWrite(IN1, HIGH);
	digitalWrite(IN2, LOW);
	analogWrite(ENA, speed);
}

void forwardRight(int speed)
{
	digitalWrite(IN3, HIGH);
	digitalWrite(IN4, LOW);
	analogWrite(ENB, speed);
}

void reverseLeft(int speed)
{
	digitalWrite(IN1, LOW);
	digitalWrite(IN2, HIGH);
	analogWrite(ENA, speed);
}

void reverseRight(int speed)
{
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
void nudgeForward(int iterations, int animationDuration)
{
	int movementDuration = animationDuration / 2;
	for (int i = 0; i < iterations; i++)
	{	
		startTime = millis();
		while (millis() - startTime < movementDuration)
		{
			forwardLeft(200);
			forwardRight(160);
		}
		delay(500);
		startTime = millis();
		while (millis() - startTime < movementDuration)
		{
			reverseLeft(200);
			reverseRight(160);
		}
	}
}

/*
 * The robot will spin clockwise until circle is pressed again.
 * It will then immediatly stop.
 */
void spinClockwise()
{
	while (PS4.isConnected())
	{
		forwardRight(200);
		reverseLeft(250);
		if (PS4.Circle())
			break;
		delay(100);
	}

	unsigned long startTime = millis();
	int brakeDuration = 700;
	while (millis() - startTime < brakeDuration)
	{
		reverseRight(200);
		forwardLeft(250);
	}
}

/**
 * The robot will spin counter-clockwise until square is pressed again.
 * It will then immediatly stop.
 **/
void spinCounterClockwise()
{
	while (PS4.isConnected())
	{
		forwardLeft(250);
		reverseRight(200);
		if (PS4.Square())
			break;
		delay(100);
	}

	unsigned long startTime = millis();
	int brakeDuration = 700;
	while (millis() - startTime < brakeDuration)
	{
		forwardRight(200);
		reverseLeft(250);
	}
}

/*
 * Setup and Loop
 * Notice loop is empty because we run it in a task
 */
void setup()
{
	Serial.begin(115200);
	PS4.begin(controllerMAC);

	pinMode(IN1, OUTPUT);
	pinMode(IN2, OUTPUT);
	pinMode(ENA, OUTPUT);

	pinMode(IN3, OUTPUT);
	pinMode(IN4, OUTPUT);
	pinMode(ENB, OUTPUT);

	l2avg.begin();
	r2avg.begin();

	mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
	mpu.setGyroRange(MPU6050_RANGE_250_DEG);
	mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

	// Set device as a Wi-Fi Station
	WiFi.mode(WIFI_STA);

	if (esp_now_init() != ESP_OK)
	{
		Serial.println("Error initializing ESP-NOW");
		return;
	}

	// Register peer
	esp_now_register_send_cb(OnDataSent);

	// Add peer
	memcpy(peerInfo.peer_addr, broadcastAddress, 6);
	peerInfo.channel = 0;
	peerInfo.encrypt = false;

	if (esp_now_add_peer(&peerInfo) != ESP_OK)
	{
		Serial.println("Failed to add peer");
		return;
	}

	xTaskCreatePinnedToCore(
		runRobot,  /* Function to implement the task */
		"RunLoop", /* Name of the task */
		10000,	   /* Stack size in words */
		NULL,	   /* Task input parameter */
		0,		   /* Priority of the task */
		&RunLoop,  /* Task handle. */
		0);		   /* Core where the task should run */

	xTaskCreatePinnedToCore(
		sendData,	/* Function to implement the task */
		"SendData", /* Name of the task */
		10000,		/* Stack size in words */
		NULL,		/* Task input parameter */
		3,			/* Priority of the task */
		&SendData,	/* Task handle. */
		1);			/* Core where the task should run */
}

void sendData(void *pvParameters)
{
	for (;;)
	{
		getMPUvalues();
		esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *)&myData, sizeof(myData));
		if (result == ESP_OK)
		{
			Serial.println("Sent with success");
		}
		else
		{
			Serial.println("Error sending the data");
		}
		delay(100);
	}
}

void runRobot(void *pvParameters)
{
	for (;;)
	{
		if (PS4.isConnected())
		{
			moveLeftWheel = PS4.L1() ? reverseLeft : forwardLeft;
			moveRightWheel = PS4.R1() ? reverseRight : forwardRight;

			if (PS4.L2())
			{
				L2value = PS4.L2Value();
				currentL2avg = l2avg.reading(L2value);
				moveLeftWheel(0.8 * currentL2avg);
				Serial.printf(">L2:%d\n", L2value);
				Serial.printf(">L2avg:%d\n", currentL2avg);
			}
			else
			{
				currentL2avg = l2avg.reading(0);
				moveLeftWheel(currentL2avg);
				Serial.printf(">oL2:%d\n", L2value);
				Serial.printf(">oL2avg:%d\n", currentL2avg);
			}

			if (PS4.R2())
			{
				R2value = PS4.R2Value();
				currentR2avg = r2avg.reading(R2value);
				moveRightWheel(currentR2avg);
				Serial.printf(">R2:%d\n", R2value);
				Serial.printf(">R2avg:%d\n", currentR2avg);
			}
			else
			{
				currentR2avg = r2avg.reading(0);
				moveRightWheel(currentR2avg);
				Serial.printf(">oR2:%d\n", R2value);
				Serial.printf(">oR2avg:%d\n", currentR2avg);
			}
			if (PS4.Cross())
			{
				nudgeForward(2, 750);
			}

			if (PS4.Circle())
			{
				spinClockwise();
			}

			if (PS4.Square())
			{
				spinCounterClockwise();
			}
		}
		// distanceCM = getProximitySensorValues();
	}
}

void loop()
{
}
