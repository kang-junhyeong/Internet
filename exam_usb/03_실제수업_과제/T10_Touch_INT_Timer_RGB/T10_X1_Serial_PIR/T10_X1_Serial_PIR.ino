/*
 * ==================================================================
 * 코드명   : T10_X1_Serial_PIR
 * 분류     : [자체] 과제 10주 응용 — 터치 대신 PIR 인체감지 센서로 (감지 중에만 색 순환)
 * 구현 기능: PIR 출력 RISING(감지 시작)·FALLING(감지 끝) 모두 CHANGE 하드웨어 인터럽트.
 *            감지되는 동안 0.2초 Ticker 로 1초마다 RED → GREEN → BLUE → 꺼짐 → RED …, 감지가 끝나면 즉시 꺼짐.
 *            색 변경을 시리얼 "[Text Log]" 로 출력. 감지 지속 시간도 출력.
 * 장/주차  : 8·9장 / 과제 10주 응용 (교재 PIR 실험 8-4·9-2 와 결합)
 * 출처     : survey/TASKS.md 10.png, original_code/CH08/CH08-05_PIRChangeLED_lec.txt, CH09/CH09-02_PIRTicker10s_lec.txt
 * 준비 부품: NodeMCU 1, PIR 센서(HC-SR501 등) 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: Ticker(코어 내장)
 * 핀 연결  : PIR OUT-D4(GPIO2), VCC-5V(Vin), GND / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω
 * 시리얼   : 115200 bps
 * 입력 예시: PIR 앞에서 움직임
 * 예상 출력: 움직임 감지 시작 → [Text Log] RED → GREEN → … → 감지 끝(3.2초) → [Text Log] 꺼짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PIR_ACTIVE_HIGH, TIMER_MS, TICKS_PER_STEP, colorOrder
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : PIR은 자체 유지시간(모듈 가변저항, 수 초)이 있어 움직임이 멈춘 뒤 그만큼 지나야 FALLING.
 *            전원 인가 후 약 30~60초 안정화 시간 동안 오동작 가능. D4는 부팅 시 HIGH 필요 → 부팅 중 감지 피할 것.
 * ==================================================================
 */

#include <Ticker.h>

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2; // D4 PIR
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean PIR_ACTIVE_HIGH = true;   // PIR 감지 = HIGH
const int TIMER_MS = 200;
const int TICKS_PER_STEP = 5;
#define ORDER_LEN 4
int colorOrder[ORDER_LEN] = {1, 2, 3, 0}; // RED → GREEN → BLUE → 꺼짐
// ===== [수정 구간 끝] =====

Ticker timer2;
String color[] = {"꺼짐", "RED", "GREEN", "BLUE", "WHITE"};

volatile boolean motionActive = false;
volatile boolean motionStart = false;
volatile boolean motionEnd = false;
volatile boolean colorChanged = false;
volatile int intCount = 0;
volatile int stepIdx = 0;
unsigned long startTime = 0;

// PIR CHANGE 인터럽트
void IRAM_ATTR detectsMovement() {
  boolean level = digitalRead(motionSensorPin);
  boolean detected = PIR_ACTIVE_HIGH ? (level == HIGH) : (level == LOW);
  if (detected && !motionActive) {
    motionActive = true; intCount = 0; stepIdx = 0; colorChanged = true; motionStart = true;
  } else if (!detected && motionActive) {
    motionActive = false;
    digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
    motionEnd = true;
  }
}

// 타이머 ISR (0.2초)
void IRAM_ATTR timerISR() {
  if (!motionActive) return;
  if (++intCount >= TICKS_PER_STEP) {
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
  pinMode(motionSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, CHANGE);
  Serial.println("\n=== PIR 감지 중 색 순환 ===");
}

void loop() {
  if (motionStart) {
    motionStart = false;
    startTime = millis();
    timer2.attach_ms(TIMER_MS, timerISR);
    Serial.println("움직임 감지 시작");
  }
  if (colorChanged) {
    colorChanged = false;
    if (motionActive) {
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("[Text Log] " + color[c]);
    }
  }
  if (motionEnd) {
    motionEnd = false;
    timer2.detach();
    RGBLED_Display(0);
    Serial.println("감지 끝(" + String((millis() - startTime) / 1000.0, 1) + "초) → [Text Log] 꺼짐");
  }
}
