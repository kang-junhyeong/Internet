#include "DHT.h" // DHT 라이브러리 삽입

const int DHTPin = 13; // D7 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22 // // DHT 타입 결정 DHT22
DHT dht(DHTPin, DHTType); // DHT 객체 생성
char choice; // 수행하고자하는 기능 입력 값(1~3)
boolean readDone = false; // 수신버퍼에서 읽고 한번만 출력

void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  Serial.println("DHT22 test!");

  dht.begin(); // DHT 센서 초기화
  Serial.println("==========================================");
  Serial.println("1. 현재 온도"); // 문자열 출력
  Serial.println("2. 현재 습도"); // 문자열 출력
  Serial.println("3. 현재 온도 및 습도"); // 문자열 출력
  Serial.println(""); // 문자열 출력
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)"); // 문자열 출력
  Serial.println("==========================================");
}

void loop() {
  if (Serial.available()) { // 수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read(); // 수신버퍼에서 1바이트 읽어오기
    readDone = true;
  }

  if (readDone) {
    float h = dht.readHumidity(); // 습도 읽기
    float t = dht.readTemperature(); // 온도 읽기

    // 읽은 값이 NaN(Not a Number)인지 확인
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    Serial.println("----------------------------------------");
    switch (choice) {
      case '1' : Serial.println("Temperature: " + (String)t + " *C "); break;
      case '2' : Serial.println("Humidity: " + (String)h + " %"); break;
      case '3' : Serial.println("Temperature: " + (String)t + " *C ");
                 Serial.println("Humidity: " + (String)h + " %");
                 break;
    }

    Serial.println("----------------------------------------");
    readDone = false;
  }
}
```[cite: 3, 4]