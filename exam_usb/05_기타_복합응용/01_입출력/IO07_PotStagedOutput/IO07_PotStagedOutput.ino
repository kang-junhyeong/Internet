/*
 * ==================================================================
 * 코드명   : IO07_PotStagedOutput
 * 분류     : [자체] 복합 응용 (교재 6-5 가변저항→RGB + 7-4 서보 결합, 단계 출력)
 * 구현 기능: 가변저항 값(0~1023)을 5단계(0~4)로 나누어 3가지 출력에 동시에 표시
 *            ① LED 막대: 단계 수만큼 LED 켜짐 (0단계 0개 … 4단계 4개)
 *            ② RGB 색  : 0 OFF, 1 BLUE, 2 GREEN, 3 YELLOW, 4 RED
 *            ③ 서보    : 0, 45, 90, 135, 180 도
 *            단계가 바뀔 때만 시리얼 출력. 각 출력은 USE_xxx 로 켜고 끌 수 있음
 * 장/주차  : 6장 아날로그 입력 + 4장 디지털 출력 + 7장 서보 / 복합
 * 출처     : 자체 제작 (참고: CH06_05_VarR_RGBLED(구간 나누기), CH07_04_Servo_Lib)
 * 준비 부품: NodeMCU 1, 가변저항 1, LED 4, 220Ω 7, RGB LED(캐소드 공통) 1, 서보 SG90 1
 * 라이브러리: Servo (코어 내장)
 * 핀 연결  : (모든 핀 사용 — 필요 없는 출력은 USE_xxx = false)
 *   | 부품       | 부품 핀     | NodeMCU                         |
 *   |------------|-------------|---------------------------------|
 *   | 가변저항   | 가운데      | A0  (양 끝 3V3/GND)             |
 *   | LED1~LED4  | +           | D5(GPIO14), D6(GPIO12), D0(GPIO16), D8(GPIO15) 각 220Ω, - 는 GND |
 *   | RGB LED    | R / G / B   | D1 / D2 / D3 (각 220Ω), 공통 GND |
 *   | 서보       | 신호        | D7 (GPIO13), +는 VIN(5V)        |
 *   ※ D8(GPIO15)은 부팅 시 LOW 여야 함 — LED+저항→GND 연결은 문제 없음 (풀업 금지)
 * 시리얼   : 115200 bps
 * 입력 예시: (가변저항 돌림)
 * 예상 출력: ADC  530 → 단계 2 | LED 2개 | RGB GREEN | 서보 90도
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → stageLimit(경계값), 핀, USE_LEDBAR/USE_RGB/USE_SERVO, 서보 각도표
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h>

// ===== [시험 수정 구간] =====
const int varRPin = 0;                       // A0 가변저항
const int ledPins[4] = {14, 12, 16, 15};     // D5, D6, D0, D8 LED 막대
const int rLedPin = 5;                       // D1
const int gLedPin = 4;                       // D2
const int bLedPin = 0;                       // D3
const int servoPin = 13;                     // D7
const int stageLimit[4] = {205, 410, 615, 820}; // 단계 경계 (ADC 이 값 이상이면 다음 단계)
const int servoAngle[5] = {0, 45, 90, 135, 180}; // 단계별 서보 각도
const boolean USE_LEDBAR = true;             // LED 막대 사용
const boolean USE_RGB = true;                // RGB 사용
const boolean USE_SERVO = true;              // 서보 사용
// ===== [수정 구간 끝] =====

// 단계별 RGB 색 (0 OFF, 1 BLUE, 2 GREEN, 3 YELLOW, 4 RED)
String colorName[5] = {"OFF", "BLUE", "GREEN", "YELLOW", "RED"};
int rTable[5] = {0, 0, 0, 1, 1};
int gTable[5] = {0, 0, 1, 1, 0};
int bTable[5] = {0, 1, 0, 0, 0};

Servo myServo;
int lastStage = -1;           // 이전 단계

// ADC 값 → 단계(0~4)
int getStage(int adc) {
  int stage = 0;
  for (int i = 0; i < 4; i++) {
    if (adc >= stageLimit[i]) stage = i + 1;
  }
  return stage;
}

// 단계에 맞게 모든 출력 갱신
void showStage(int stage) {
  if (USE_LEDBAR) {
    for (int i = 0; i < 4; i++) {
      digitalWrite(ledPins[i], (i < stage) ? HIGH : LOW);  // 단계 수만큼 켬
    }
  }
  if (USE_RGB) {
    digitalWrite(rLedPin, rTable[stage]);
    digitalWrite(gLedPin, gTable[stage]);
    digitalWrite(bLedPin, bTable[stage]);
  }
  if (USE_SERVO) {
    myServo.write(servoAngle[stage]);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  if (USE_SERVO) myServo.attach(servoPin, 500, 2400);
  Serial.println();
  Serial.println("===== 가변저항 → 5단계 출력 =====");
}

void loop() {
  int adcRValue = analogRead(varRPin);
  int stage = getStage(adcRValue);
  if (stage != lastStage) {          // 단계가 바뀔 때만
    lastStage = stage;
    showStage(stage);
    char buf[16];
    sprintf(buf, "ADC %4d", adcRValue);
    Serial.println(String(buf) + " → 단계 " + String(stage)
                   + " | LED " + String(stage) + "개 | RGB " + colorName[stage]
                   + " | 서보 " + String(servoAngle[stage]) + "도");
  }
  delay(50);
}
