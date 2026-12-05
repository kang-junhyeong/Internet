/*
 * ==================================================================
 * 코드명   : CH09_01_TickerLEDBlink
 * 분류     : [수업] 강의 [실습 1] p.15~16 / 교재 [실험 9-1] p.239~240 (원문 그대로)
 * 구현 기능: Ticker 타이머 인터럽트로 2초마다 D5 LED 반전 (2초 켜짐 / 2초 꺼짐), loop는 비어 있음
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 강의 [10주] p.15~16, 교재 p.239~240, original_code/CH09/CH09-01_TickerLEDBlink_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1
 * 라이브러리: Ticker (★ESP8266 코어 내장판 — attach/attach_ms/detach. 별도 설치 불필요.
 *            "Ticker by Stefan Staub"은 API가 달라 이 코드와 맞지 않음. 컴파일 로그 Used library 경로가
 *            ...\esp8266\3.1.2\libraries\Ticker 인지 확인)
 * 핀 연결  : D5(GPIO14)-220Ω-LED(+), LED(-)-GND (정논리)
 * 시리얼   : 115200 bps (출력 없음)
 * 입력 예시: 없음
 * 예상 출력: LED 2초 켜짐 / 2초 꺼짐 반복
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀, 주기(초)
 * 원본 대비: 강의판 기준 수정 없음(주기를 상수 BLINK_SEC로 뺌). 교재판은 changeState에 IRAM_ATTR이 붙음
 *            (Ticker 콜백은 하드웨어 ISR이 아니라 코어 소프트웨어 타이머에서 호출되므로 없어도 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h> // Ticker 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const float BLINK_SEC = 2;  // 반전 주기(초) — attach는 초 단위, ms 단위는 attach_ms
// ===== [수정 구간 끝] =====

Ticker blinker; // Ticker 객체 생성

// Ticker 타이머 ISR
void changeState() {
  digitalWrite(ledPin, !(digitalRead(ledPin))); // ledPin 값을 반전
}

void setup(){
  Serial.begin(115200); // 통신속도 설정
  pinMode(ledPin,OUTPUT); // LED 핀 출력 설정
  blinker.attach(BLINK_SEC, changeState); //2초 마다 ISR 호출 및 타이머 시작
}

void loop(){

}
