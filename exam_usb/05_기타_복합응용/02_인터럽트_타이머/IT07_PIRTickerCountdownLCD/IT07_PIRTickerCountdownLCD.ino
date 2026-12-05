/*
 * ==================================================================
 * 코드명   : IT07_PIRTickerCountdownLCD
 * 분류     : [자체] 복합 응용 (교재 실험 9-2 PIR + Ticker 10초 확장 + 10장 I2C LCD)
 * 구현 기능: PIR 상승에지 하드웨어 인터럽트 → Ticker 1초 타이머로 10초 카운트다운 시작
 *            카운트다운 동안 LED ON, LCD 2행에 "Remain: 7 s" 표시, 0 이 되면 LED OFF + "Waiting..."
 *            카운트다운 중 다시 감지되면 10초부터 다시 시작 (교재 9-2 와 같은 재시작 동작)
 *            ※ 교재 9-2 원문은 ISR 안에서 Serial/Ticker attach — 여기서는 ISR 은 플래그만, 나머지는 loop
 * 장/주차  : 8장 HW 인터럽트 + 9장 타이머 인터럽트 + 10장 LCD / 복합
 * 출처     : 자체 제작 (참고: CH09_02_PIRTicker10s(교재 9-2), CH09_07_MQTTPIRTicker(플래그 구조), CH10_03_LCDCounter)
 * 준비 부품: NodeMCU 1, PIR(SEN0171) 1, LED 1, 220Ω 1, I2C LCD 16x2 1
 * 라이브러리: Ticker·Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  :
 *   | 부품      | 부품 핀   | NodeMCU                     |
 *   |-----------|-----------|-----------------------------|
 *   | PIR       | OUT       | D4 (GPIO2), VCC=3V3(또는 VIN) |
 *   | LED       | + / -     | D5 (GPIO14) -220Ω / GND     |
 *   | I2C LCD   | SDA / SCL | D2 (GPIO4) / D1 (GPIO5), VCC=VIN(5V) |
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력: 시리얼 "움직임 감지!!! (1번째) → 10초 카운트다운"  "남은 시간 : 9" … "카운트다운 종료 → LED OFF"
 *            LCD   "Motion: 1" / "Remain: 9 s"  →  "Motion: 1" / "Waiting..."
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → timeSeconds(카운트 초), 핀, LCD 주소
 * 원본 대비: 해당 없음(자체 제작, 교재 9-2 를 플래그 패턴 + LCD 로 확장)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const int ledPin = 14;           // D5 LED
const int motionSensorPin = 2;   // D4 PIR
#define timeSeconds 10           // 카운트다운 시간(초)
// ===== [수정 구간 끝] =====

Ticker timer2;                         // 1초 타이머
volatile boolean motionFlag = false;   // PIR ISR → loop
volatile boolean tickFlag = false;     // Ticker → loop
volatile int remain = 0;               // 남은 초
boolean counting = false;              // 카운트다운 중인지
int motionCount = 0;                   // 감지 횟수

// PIR 하드웨어 ISR: 플래그만
void IRAM_ATTR detectsMovement() {
  motionFlag = true;
}

// Ticker 콜백(1초): 남은 시간 감소, 0 이면 타이머 종료
void IRAM_ATTR countDown() {
  if (remain > 0) remain--;
  if (remain == 0) timer2.detach();
  tickFlag = true;
}

// LCD 한 줄 출력 (공백으로 잔상 제거)
void lcdPrintLine(int row, String text) {
  while (text.length() < 16) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  pinMode(motionSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING); // 상승에지

  lcd.init();
  lcd.backlight();
  lcdPrintLine(0, "Motion: 0");
  lcdPrintLine(1, "Waiting...");
  Serial.println();
  Serial.println("===== PIR → " + String(timeSeconds) + "초 카운트다운 (LCD) =====");
}

void loop() {
  // 1) 움직임 감지 → 카운트다운 (재)시작
  if (motionFlag) {
    motionFlag = false;
    motionCount++;
    timer2.detach();                 // 진행 중이면 멈추고
    remain = timeSeconds;            // 처음부터 다시
    timer2.attach(1, countDown);     // 1초 타이머 시작
    counting = true;
    digitalWrite(ledPin, HIGH);      // LED ON
    Serial.println("움직임 감지!!! (" + String(motionCount) + "번째) → " + String(timeSeconds) + "초 카운트다운");
    lcdPrintLine(0, "Motion: " + String(motionCount));
    lcdPrintLine(1, "Remain: " + String(timeSeconds) + " s");
  }

  // 2) 1초마다 표시 갱신
  if (tickFlag) {
    tickFlag = false;
    int r = remain;
    if (counting && r > 0) {
      Serial.println("남은 시간 : " + String(r));
      lcdPrintLine(1, "Remain: " + String(r) + " s");
    } else if (counting && r == 0) {
      counting = false;
      digitalWrite(ledPin, LOW);     // LED OFF
      Serial.println("카운트다운 종료 → LED OFF");
      lcdPrintLine(1, "Waiting...");
    }
  }
}
