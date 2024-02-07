#include <esp_now.h>
#include <WiFi.h>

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

void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
  
  // Acceleration values
  Serial.print(">accX:");
  Serial.println(myData.accX);
  
  Serial.print(">accY:");
  Serial.println(myData.accY);
  
  Serial.print(">accZ:");
  Serial.println(myData.accZ);

  // Gyroscope values
  Serial.print(">gyroX:");
  Serial.println(myData.gyroX);
  
  Serial.print(">gyroY:");
  Serial.println(myData.gyroY);
  
  Serial.print(">gyroZ:");
  Serial.println(myData.gyroZ);

  // Temperature
  Serial.print(">temp:");
  Serial.println(myData.temp);
}
 
void setup(){
  Serial.begin(115200);
  
  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
}
 
void loop(){

}