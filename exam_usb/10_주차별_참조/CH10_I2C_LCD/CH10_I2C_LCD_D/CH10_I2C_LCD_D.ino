// ============================================================
// CH10 / 패턴 D — 1초마다 카운트값 LCD 갱신
// [키워드] LCD, Ticker, 카운터
// [동작] Ticker 플래그 → loop 카운트 → LCD
// [배선] LCD SDA D2 SCL D1 VCC/GND
// [물리적 배선 — I2C LCD 16×2 (주소 0x27)]
// 뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] 대부분의 I2C LCD 모듈은 5V 필요; SDA/SCL은 3.3V 신호 허용
// [공통] LCD_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LCD_Common.h", <Ticker.h>
// GLOBAL: LCD_ADDRESS, ticker, tickFlag, count
// FUNCTION: onTick
// SETUP: Serial.begin(115200); lcd.init(); lcd.backlight(); lcd.setCursor(0, 0); ticker.attach(1.0, onTick)
// LOOP: Ticker 플래그 → loop 카운트 → LCD (해당 조건문과 처리 부분 복사).
// [수정] 주기/초기값/출력 좌표 변경. 콜백에서 LCD 호출 금지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define LCD_ADDRESS 0x27 // [수정] LCD 주소

// ===== [1. INCLUDE] =====
#include "LCD_Common.h"

#include <Ticker.h>

// ===== [시험 수정 구간] =====
// ===== [수정 구간 끝] =====


// ===== [2. GLOBAL] =====
Ticker   ticker;
volatile bool tickFlag = false; // ISR → loop 신호 플래그
int count = 0;


// ===== [3. FUNCTION] =====
void onTick() {
  tickFlag = true; // ISR: 플래그만 세움 (Serial·LCD 호출 금지)
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Counter:");

  ticker.attach(1.0, onTick); // 1초마다 onTick 호출
}


// ===== [5. LOOP] =====
void loop() {
  if (tickFlag) {
    tickFlag = false;
    count++;

    lcd.setCursor(0, 1);
    lcd.print("Count: ");
    lcd.print(count);
    lcd.print("   "); // 자리수 변화 시 잔상 제거

    Serial.println("Count: " + String(count));
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define LCD_ADDRESS 0x27 // [수정] LCD 주소
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#ifndef LCD_ADDRESS
#define LCD_ADDRESS 0x27 // [수정] 실제 모듈 주소
#endif
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

#include <Ticker.h>

// ===== [시험 수정 구간] =====
// ===== [수정 구간 끝] =====

Ticker   ticker;
volatile bool tickFlag = false; // ISR → loop 신호 플래그
int count = 0;

void onTick() {
  tickFlag = true; // ISR: 플래그만 세움 (Serial·LCD 호출 금지)
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Counter:");

  ticker.attach(1.0, onTick); // 1초마다 onTick 호출
}

void loop() {
  if (tickFlag) {
    tickFlag = false;
    count++;

    lcd.setCursor(0, 1);
    lcd.print("Count: ");
    lcd.print(count);
    lcd.print("   "); // 자리수 변화 시 잔상 제거

    Serial.println("Count: " + String(count));
  }
}

*/
