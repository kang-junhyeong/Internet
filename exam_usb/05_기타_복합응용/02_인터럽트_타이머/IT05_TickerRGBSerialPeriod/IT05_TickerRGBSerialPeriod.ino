/*
 * ==================================================================
 * 코드명   : IT05_TickerRGBSerialPeriod
 * 분류     : [자체] 복합 응용 (교재 실험 9-4/9-5 RGB Ticker + 시리얼 주기 변경)
 * 구현 기능: Ticker 로 RGB LED 색을 OFF→RED→GREEN→BLUE 순서로 순환
 *            시리얼로 주기(ms) 입력하면 즉시 Ticker 재설정 (예: 200 → 0.2초마다)
 *            STOP = 정지(현재 색 유지), START = 재시작, S = 상태
 *            색이 바뀔 때 loop 에서 시리얼로 색 이름 출력
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 자체 제작 (참고: CH09_04_RGBTicker1s, CH09_05_RGBTicker100ms — colorChange(), RGBLED_Display())
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1, 220Ω 3
 * 라이브러리: Ticker (코어 내장)
 * 핀 연결  :
 *   | 부품    | 부품 핀    | NodeMCU                         |
 *   |---------|------------|---------------------------------|
 *   | RGB LED | R / G / B  | D1 (GPIO5) / D2 (GPIO4) / D3 (GPIO0) 각 220Ω |
 *   |         | 공통(-)    | GND                             |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 200   /   STOP   /   START   /   S
 * 예상 출력: 주기 변경 → 200 ms
 *            색 → RED / 색 → GREEN / ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 기본 주기, 최소/최대 주기, PRINT_COLOR
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h"

// ===== [시험 수정 구간] =====
const int rLedPin = 5;       // D1
const int gLedPin = 4;       // D2
const int bLedPin = 0;       // D3
unsigned long colorPeriod = 1000;      // 기본 주기(ms)
const unsigned long PERIOD_MIN = 50;   // 허용 최소(ms)
const unsigned long PERIOD_MAX = 10000;// 허용 최대(ms)
const boolean PRINT_COLOR = true;      // 색 바뀔 때마다 출력 (주기가 짧으면 false 권장)
// ===== [수정 구간 끝] =====

Ticker timer2;
volatile int colorSelect = 0;          // 0:OFF 1:RED 2:GREEN 3:BLUE
int lastColor = -1;
boolean running = true;
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};

// Ticker 콜백: 색 번호 증가 (0~3 순환)
void IRAM_ATTR colorChange() {
  colorSelect++;
  if (colorSelect == 4) colorSelect = 0;
}

// 번호에 따라 RGB 출력
void RGBLED_Display(int Num) {
  digitalWrite(rLedPin, Num == 1 ? HIGH : LOW);
  digitalWrite(gLedPin, Num == 2 ? HIGH : LOW);
  digitalWrite(bLedPin, Num == 3 ? HIGH : LOW);
}

// Ticker 를 현재 주기로 다시 시작
void restartTicker() {
  timer2.detach();
  timer2.attach_ms(colorPeriod, colorChange);
  running = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  restartTicker();
  Serial.println();
  Serial.println("===== Ticker RGB 순환 =====");
  Serial.println("숫자(" + String(PERIOD_MIN) + "~" + String(PERIOD_MAX) + "): 주기 ms, STOP, START, S");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "STOP") {
      timer2.detach();
      running = false;
      Serial.println("정지 (현재 색 " + colorName[colorSelect] + " 유지)");
    } else if (rcvString == "START") {
      restartTicker();
      Serial.println("재시작 (주기 " + String(colorPeriod) + " ms)");
    } else if (rcvString == "S") {
      Serial.println("[상태] " + String(running ? "동작" : "정지") + ", 주기 " + String(colorPeriod)
                     + " ms, 현재 색 " + colorName[colorSelect]);
    } else if (rcvString.length() > 0 && isDigit(rcvString[0])) {
      unsigned long p = rcvString.toInt();
      if (p >= PERIOD_MIN && p <= PERIOD_MAX) {
        colorPeriod = p;
        restartTicker();
        Serial.println("주기 변경 → " + String(colorPeriod) + " ms");
      } else {
        Serial.println("범위 오류: " + String(PERIOD_MIN) + "~" + String(PERIOD_MAX) + " ms");
      }
    } else if (rcvString.length() > 0) {
      Serial.println("알 수 없는 명령: " + rcvString);
    }
  }

  // 2) 색이 바뀌었으면 출력
  int c = colorSelect;
  if (c != lastColor) {
    lastColor = c;
    RGBLED_Display(c);
    if (PRINT_COLOR) Serial.println("색 → " + colorName[c]);
  }
}
