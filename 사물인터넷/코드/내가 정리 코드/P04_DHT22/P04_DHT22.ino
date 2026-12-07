// [전역]
#include "DHT.h"
const int DHTPin = 13;    // D7 (LoRa 안 쓰면 D6=12)
#define DHTType DHT22     // DHT11이면 DHT11로 수정
DHT dht(DHTPin, DHTType);

// [setup]
pinMode(DHTPin, INPUT);
dht.begin();

// [loop 또는 함수] 온습도 읽기
float h = dht.readHumidity();
float t = dht.readTemperature();
if (isnan(h) || isnan(t)) {
  Serial.println("DHT 센서 읽기 실패!");
} else {
  Serial.println("Temp: " + String(t, 1) + " C, Humi: " + String(h, 1) + " %");
}