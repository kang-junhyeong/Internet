#include "DHT.h"

const int DHTPin = 13;
#define DHTType DHT22
DHT dht(DHTPin, DHTType);

void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    return;
  }
  Serial.println("--------------------");
  Serial.println("Humidity: " + (String)h + " %");
  Serial.println("Temperature: " + (String)t + " *C ");
  Serial.println();

  Serial.println("RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다.");
  ESP.deepSleep(0);
}