#include <Ticker.h>     // Ticker 라이브러리 삽입
const int ledPin = 14;  // D5 LED에 연결된 핀 번호 정의
Ticker blinker;         // Ticker 객체 생성
// Ticker 타이머 ISR
void changeState() {
  digitalWrite(ledPin, !(digitalRead(ledPin)));  // ledPin 값을 반전
}
void setup() {
  Serial.begin(115200);            // 통신속도 설정
  pinMode(ledPin, OUTPUT);         // LED 핀 출력 설정
  blinker.attach(2, changeState);  //2초 마다 ISR 호출 및 타이머 시작
}
void loop() {
}