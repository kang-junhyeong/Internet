#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

String myString=""; //BT로부터 수신된 문자열을 저장하는 변수 선언

void setup() {
  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(115200); // BT와 시리얼 개방, [실험 13-1]에서 설정된 통신속도로 설정
}

void loop() {
  while (Serial3.available()) { // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    char myChar = (char) Serial3.read(); //버퍼에서 1바이트 읽어오기
    myString+=myChar; //수신문자를 문자열에 추가
    delay(5); // 5ms 지연
  }

  if (!myString.equals("")) { //수신문자열이 비어있는지 확인
    Serial.println("input value : "+myString); // 수신문자열을 시리얼 모니터에 출력
    myString=""; //수신문자열을 초기화
  }
}