#include <Wire.h>  // I2C 라이브러리 삽입

unsigned long lastTime = 0;      // millis() 함수가 리턴한 이전 시간을 저장하는 변수
byte lightSensorAddress = 0x23;  // 7비트 조도센서 주소(0x00100011)
byte lightSensorCmd = 0x10;      // continuously H-resolution mode 지정
byte numReadByte;                // 조도센서로부터 읽을 바이트 수를 저장하는 변수 선언
byte firstByte, secondByte;      // 조도센서로부터 읽을 2바이트를 저장할 변수 선언

void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Wire.begin();          // I2C 객체 시작
}

void loop() {
  if (millis() - lastTime > 2000) {  // 2초가 지났는지 확인
    lastTime = millis();             // 현재시간을 이전시간에 저장

    // 조도센서 주소 0x23에 0(쓰기)을 붙인 값을 슬레이브에 전달
    Wire.beginTransmission(lightSensorAddress);
    Wire.write(lightSensorCmd);  // "continuously H-resolution mode" 커맨드 전달
    Wire.endTransmission();      // write() 함수에 의해 버퍼에 저장된 바이트를 전송

    numReadByte = 2;  // 슬레이브 장치로부터 읽을 바이트 수 설정
    // 마스터가 슬레이브에 바이트수 만큼의 데이터 요청
    Wire.requestFrom(lightSensorAddress, numReadByte);
    while (Wire.available() < 2);  // 2바이트 수신대기

    firstByte = Wire.read();                           // 첫 번째 바이트를 읽음
    secondByte = Wire.read();                          // 두 번째 바이트를 읽음
    float lux = (firstByte * 256 + secondByte) / 1.2;  // 조도 값 계산
    Serial.println(lux);                               // 시리얼 모니터에 조도 값 출력
  }
}