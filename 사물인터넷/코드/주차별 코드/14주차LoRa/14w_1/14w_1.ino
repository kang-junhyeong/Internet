#include <SoftwareSerial.h>  // 소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12                       // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14                       // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin);  // SoftwareSerial 객체 생성

void setup() {
  Serial.begin(115200);   // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200);  // LoRa 모듈과 시리얼 개방, 통신속도는 초기값(115200)으로 설정
}

void loop() {
  if (Serial2.available() > 0) {   // 수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
    while (Serial2.available()) {  // 수신버퍼에 수신 데이터가 있는 동안 동작
      char ch = Serial2.read();    // 버퍼에서 1바이트 읽어오기
      Serial.print(ch);            // 읽어온 데이터를 시리얼 모니터에 출력
    }
  }

  if (Serial.available() > 0) {    // 수신버퍼에 수신 데이터가 있는지 확인 (시리얼 모니터로부터 수신)
    String cmd = "";               // AT 커맨드를 저장할 변수 초기화
    while (Serial.available()) {   // 수신버퍼에 수신 데이터가 있는 동안 동작
      cmd += (char)Serial.read();  // 버퍼에서 1바이트씩 읽어와 커맨드 스트링에 추가
    }
    Serial2.print(cmd);  // 읽어온 AT 커맨드를 LoRa 모듈로 송신
  }
}