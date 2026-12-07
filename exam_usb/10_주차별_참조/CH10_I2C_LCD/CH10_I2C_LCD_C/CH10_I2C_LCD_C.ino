// ============================================================
// CH10 / 패턴 C — lux를 LCD에 표시
// [키워드] LCD, BH1750, 조도
// [동작] 측정 명령 → 2바이트 확인 → LCD
// [배선] LCD/BH1750 SDA D2 SCL D1 공통 GND, 주소 다르게
// [물리적 배선 — I2C LCD 16×2 (주소 0x27)]
// 뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] 대부분의 I2C LCD 모듈은 5V 필요; SDA/SCL은 3.3V 신호 허용
// [물리적 배선 — BH1750 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC  → 3.3V
//   GND  → GND
//   SCL  → D1(GPIO5)
//   SDA  → D2(GPIO4)
//   ADDR → GND (I2C 주소 0x23) / VCC이면 0x5C
// [공통] LCD_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LCD_Common.h", <Wire.h>
// GLOBAL: LCD_ADDRESS, BH1750_ADDR
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Wire.begin(); lcd.init(); lcd.backlight(); Wire.beginTransmission(BH1750_ADDR); Wire.write(0x01); Wire.endTransmission(); lcd.setCursor(0, 0)
// LOOP: 측정 명령 → 2바이트 확인 → LCD (해당 조건문과 처리 부분 복사).
// [수정] 주소/출력 위치 변경. 센서 데이터 확인 후 출력.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define LCD_ADDRESS 0x27 // [수정] LCD 주소

// ===== [1. INCLUDE] =====
#include "LCD_Common.h"

#include <Wire.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define BH1750_ADDR 0x23 // [수정] ADDR핀 VCC → 0x5C
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Wire.begin(); // SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();

  // BH1750 전원 ON
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01);
  Wire.endTransmission();

  lcd.setCursor(0, 0);
  lcd.print("BH1750 Lux Meter");
}


// ===== [5. LOOP] =====
void loop() {
  // 측정 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10); // Continuously H-Resolution Mode
  Wire.endTransmission();
  delay(180);

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    float lux = (hi * 256 + lo) / 1.2;

    lcd.setCursor(0, 1);
    lcd.print("Lux: ");
    lcd.print(lux, 1);
    lcd.print("    "); // 이전 자리수 지우기

    Serial.print("조도: "); Serial.print(lux, 1); Serial.println(" lx");
  }

  delay(820);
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

#include <Wire.h>

// ===== [시험 수정 구간] =====
#define BH1750_ADDR 0x23 // [수정] ADDR핀 VCC → 0x5C
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  Wire.begin(); // SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();

  // BH1750 전원 ON
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01);
  Wire.endTransmission();

  lcd.setCursor(0, 0);
  lcd.print("BH1750 Lux Meter");
}

void loop() {
  // 측정 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10); // Continuously H-Resolution Mode
  Wire.endTransmission();
  delay(180);

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    float lux = (hi * 256 + lo) / 1.2;

    lcd.setCursor(0, 1);
    lcd.print("Lux: ");
    lcd.print(lux, 1);
    lcd.print("    "); // 이전 자리수 지우기

    Serial.print("조도: "); Serial.print(lux, 1); Serial.println(" lx");
  }

  delay(820);
}

*/
