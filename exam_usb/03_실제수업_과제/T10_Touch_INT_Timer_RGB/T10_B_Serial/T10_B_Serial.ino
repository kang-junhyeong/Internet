/*
 * ==================================================================
 * 코드명   : T10_B_Serial
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 10주에서 MQTT 모니터링을 시리얼 출력으로 대체 (오프라인판)
 * 구현 기능: 터치 CHANGE 하드웨어 인터럽트 + 0.2초 Ticker 타이머 인터럽트.
 *            터치 중 1초마다 RED → GREEN → BLUE → 꺼짐 → RED … (터치 즉시 RED), 떼면 즉시 꺼짐.
 *            색이 바뀔 때마다 "[Text Log] 색" 출력 (MQTT Text Log 대체). 0.2초 틱 확인용 SHOW_TICK 옵션.
 * 장/주차  : 8장 + 9장 / 과제 10주
 * 출처     : survey/TASKS.md 10.png, original_code/CH09/CH09-05_RGBTicker100ms_book.txt, CH08/CH08-06_TouchRGB_book.txt
 * 준비 부품: NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: Ticker(코어 내장)
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 터치 유지 → 뗌
 * 예상 출력: 터치 시작 → [Text Log] RED → [Text Log] GREEN → [Text Log] BLUE → [Text Log] 꺼짐
 *            → [Text Log] RED → 터치 해제 → [Text Log] 꺼짐(터치 해제)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, TOUCH_ACTIVE_LOW, TIMER_MS, TICKS_PER_STEP, colorOrder, START_IMMEDIATE
 * 원본 대비: 과제 원문의 MQTT 발행 → Serial 출력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean TOUCH_ACTIVE_LOW = true;   // 터치=LOW (원문: 터치할 때 하강 에지)
const int TIMER_MS = 200;                // 타이머 인터럽트 0.2초
const int TICKS_PER_STEP = 5;            // 5틱 = 1초
const boolean START_IMMEDIATE = true;    // 터치 즉시 첫 색
const boolean SHOW_TICK = false;         // true: 0.2초 틱마다 "tick n" 출력 (확인용)
#define ORDER_LEN 4
int colorOrder[ORDER_LEN] = {1, 2, 3, 0}; // RED → GREEN → BLUE → 꺼짐
// ===== [수정 구간 끝] =====

Ticker timer2;
String color[] = {"꺼짐", "RED", "GREEN", "BLUE", "WHITE"};

volatile boolean touchActive = false;
volatile boolean touchStart = false;
volatile boolean touchEnd = false;
volatile boolean colorChanged = false;
volatile boolean tickFlag = false;
volatile int intCount = 0;
volatile int stepIdx = 0;

// 하드웨어 인터럽트 ISR (CHANGE)
void IRAM_ATTR touchChange() {
  boolean level = digitalRead(touchSensorPin);
  boolean touched = TOUCH_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
  if (touched && !touchActive) {          // 하강 에지(터치)
    touchActive = true;
    intCount = 0;
    stepIdx = START_IMMEDIATE ? 0 : ORDER_LEN - 1;
    if (START_IMMEDIATE) colorChanged = true;
    touchStart = true;
  } else if (!touched && touchActive) {   // 상승 에지(뗌) → 즉시 끔
    touchActive = false;
    digitalWrite(rLedPin, LOW);
    digitalWrite(gLedPin, LOW);
    digitalWrite(bLedPin, LOW);
    touchEnd = true;
  }
}

// 타이머 ISR (0.2초)
void IRAM_ATTR timerISR() {
  if (!touchActive) return;
  intCount++;
  tickFlag = true;
  if (intCount >= TICKS_PER_STEP) {
    intCount = 0;
    stepIdx = (stepIdx + 1) % ORDER_LEN;
    colorChanged = true;
  }
}

// RGB LED 색 표시 (0:꺼짐, 1:RED, 2:GREEN, 3:BLUE, 4:WHITE)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  pinMode(touchSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchChange, CHANGE);
  Serial.println("\n=== 과제 10주 시리얼판: 터치하고 있으면 1초마다 색 변경 ===");
}

void loop() {
  if (touchStart) {
    touchStart = false;
    timer2.attach_ms(TIMER_MS, timerISR);
    Serial.println("터치 시작 → 타이머(" + String(TIMER_MS) + "ms) 시작");
  }
  if (tickFlag) {
    tickFlag = false;
    if (SHOW_TICK) Serial.println("tick " + String(intCount));
  }
  if (colorChanged) {
    colorChanged = false;
    if (touchActive) {
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("[Text Log] " + color[c]);
    }
  }
  if (touchEnd) {
    touchEnd = false;
    timer2.detach();
    RGBLED_Display(0);
    Serial.println("터치 해제 → [Text Log] 꺼짐(터치 해제)");
  }
}
