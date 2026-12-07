#include <Wire.h>  // I2C 라이브러리 삽입

void setup() {
  Wire.begin();                     // I2C 객체 시작
  Serial.begin(115200);             // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial.println("\nI2C Scanner");  // 문자열 출력
}

void loop() {
  Serial.println("\nI2C 장치 스캔 중 ...");

  int deviceCount = 0;  // 슬레이브 디바이스 개수를 저장하는 변수
  for (int address = 1; address < 127; address++) {
    Wire.beginTransmission(address);    // 장치와 통신 시작
    if (Wire.endTransmission() == 0) {  // 응답 확인
      Serial.print(" - 장치 발견 : 0x");
      Serial.println(address, HEX);  // 장치 주소 출력
      deviceCount++;
    }
    delay(5);  // 안정성을 위한 짧은 지연
  }

  if (deviceCount == 0) {
    Serial.println(" I2C 장치 없음\n");
  } else {
    Serial.print(" ==> 발견 된 I2C 장치 : ");
    Serial.println(deviceCount);
  }

  delay(5000);  // 5초 후 다시 스캔
}