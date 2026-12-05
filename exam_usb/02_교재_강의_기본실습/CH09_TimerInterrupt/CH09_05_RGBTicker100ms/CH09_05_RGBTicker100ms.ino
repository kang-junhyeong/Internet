/*
 * ==================================================================
 * 코드명   : CH09_05_RGBTicker100ms
 * 분류     : [수업] 교재 [실험 9-5] ESP8266_Ticker_RGBLEDCtrl_100msTimer p.247~249 (교재 전용, 원문 그대로)
 * 구현 기능: Ticker 0.1초(attach_ms(100)) 인터럽트를 ISR 안에서 10번 세어(=1초) 색 변경
 *            끄기→빨강→초록→파랑→끄기… (짧은 주기 타이머로 긴 주기 만들기 패턴)
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 교재 p.247~249, original_code/CH09/CH09-05_RGBTicker100ms_book.txt
 * 준비 부품: NodeMCU 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 3
 * 라이브러리: Ticker (ESP8266 코어 내장, 설치 불필요)
 * 핀 연결  : RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM(캐소드)-GND
 * 시리얼   : 사용 안 함
 * 입력 예시: 없음
 * 예상 출력: 1초 간격 끄기 → 빨강 → 초록 → 파랑 → 끄기 …
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, TICK_MS, COUNT_FOR_CHANGE
 *            (과제 10주처럼 "0.2초 인터럽트로 1초마다"면 TICK_MS=200, COUNT_FOR_CHANGE=5)
 * 원본 대비: 수정 없음 (주기 100과 횟수 10을 상수로 뺌)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h" // Ticker 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const unsigned long TICK_MS = 100;  // 타이머 주기(ms)
const int COUNT_FOR_CHANGE = 10;    // 몇 번마다 색 변경 (100ms × 10 = 1초)
// ===== [수정 구간 끝] =====

Ticker timer2; // Ticker 객체 생성
volatile int colorSelect=0; //색 선택을 저장하는 변수 선언
volatile int intCount=0; //인터럽트 발생 횟수를 저장하는 변수

// 타이머 ISR: 0.1초마다 횟수 증가, 10번이면 색 변경
void IRAM_ATTR colorChange() { // 인터럽트 서비스 루틴
  intCount++; // 0.1초 마다 인터럽트 횟수 증가
  if(intCount == COUNT_FOR_CHANGE) { //1초에 도달했는지 확인
    colorSelect++;  // 색 선택 값 증가
    if(colorSelect == 4) colorSelect=0; // 4의 배수이면 초기화
    intCount=0; //인터럽트 횟수를 초기화
  }
}

// 번호에 따라 RGB LED 색 출력 (0:끄기, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
      break;
    case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
      break;
    case 2 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
      break;
    case 3 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
      break;
  }
}

void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)

  timer2.attach_ms(TICK_MS, colorChange); // 타이머를 0.1초로 설정, 타이머 시작
}

void loop() {
   RGBLED_Display(colorSelect); // RGB LED  색 표시
                                // (0:끄기, 1:빨간색, 2:초록색, 3:파란색)
}
