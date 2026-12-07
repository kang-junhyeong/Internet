#include <SoftwareSerial.h>  //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12  // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13  // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정

SoftwareSerial Serial3(RxPin, TxPin);  // SoftwareSerial 인스턴스 생성

void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(115200);   // 블루투스 모듈과 시리얼 개방, 통신속도는 초기값(9600)으로 설정
}

void loop() {
  if (Serial.available() > 0) {                 //수신버퍼에 수신 데이터가 있는지 확인 (시리얼 모니터로부터 수신)
    String cmd = Serial.readStringUntil('\n');  //수신버퍼에서 커맨드 종료 문자까지 읽음
    Serial.println();
    Serial.print(cmd + " :");  // 시리얼 모니터에 AT 커맨드 출력
    Serial3.print(cmd);        // 읽어온 AT 커맨드를 블루투스 모듈로 송신
  }

  if (Serial3.available() > 0) {   // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    while (Serial3.available()) {  // 수신버퍼에 수신 데이터가 있는 동안 동작
      char ch = Serial3.read();    //버퍼에서 1바이트 읽어오기
      Serial.print(ch);            // 읽어온 데이터를 시리얼 모니터에 출력
    }
  }
}