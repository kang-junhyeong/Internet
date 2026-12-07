#include "DHT.h"

const int DHTPin = 13;
#define DHTType DHT22
DHT dht(DHTPin, DHTType);

unsigned long lastTime = 0;
const unsigned long sTime = 30000000;
int readingNum = 0;

void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  if (millis() - lastTime >= 2000) {
    lastTime = millis();
    readingNum++;
    Serial.println("\nNumber of Reading : " + String(readingNum));

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 값을 읽는데 실패 !");
      return;
    }
    Serial.println("Humidity: " + (String)h + " %");
    Serial.println("Temperature: " + (String)t + " *C ");

    if (readingNum == 5) {
      Serial.println();
      Serial.println("30초 동안 수면모드로 들어 갑니다.");
      Serial.println();
      ESP.deepSleep(sTime);
    }
  }
}