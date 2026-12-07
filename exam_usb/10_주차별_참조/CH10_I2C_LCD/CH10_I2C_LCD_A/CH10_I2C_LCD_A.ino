// ============================================================
// CH10 / 패턴 A — 0 0 Hello World를 입력해 LCD 표시
// [키워드] LCD, 열 행 문자열, 0-based
// [동작] 입력 → 좌표/문자열 파싱 → LCD 출력
// [배선] LCD SDA D2 SCL D1 VCC/GND; I2C 전압 확인
// [물리적 배선 — I2C LCD 16×2 (주소 0x27)]
// 뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] 대부분의 I2C LCD 모듈은 5V 필요; SDA/SCL은 3.3V 신호 허용
// [공통] LCD_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LCD_Common.h"
// GLOBAL: LCD_ADDRESS
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); lcd.init(); lcd.backlight(); lcd.setCursor(0, 0)
// LOOP: 입력 → 좌표/문자열 파싱 → LCD 출력 (해당 조건문과 처리 부분 복사).
// [수정] 주소/좌표 범위 변경. 문자열 행 열 순서면 E.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define LCD_ADDRESS 0x27 // [수정] LCD 주소

// ===== [1. INCLUDE] =====
#include "LCD_Common.h"

// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Serial LCD Ready");
  Serial.println("입력 형식: 열 행 문자열");
  Serial.println("예시: 0 0 Hello World");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() == 0) return;

    // "열 행 문자열" 파싱
    int firstSpace  = input.indexOf(' ');
    if (firstSpace < 0) { Serial.println("형식 오류"); return; }

    int secondSpace = input.indexOf(' ', firstSpace + 1);
    if (secondSpace < 0) { Serial.println("형식 오류"); return; }

    int col  = input.substring(0, firstSpace).toInt();
    int row  = input.substring(firstSpace + 1, secondSpace).toInt();
    String text = input.substring(secondSpace + 1);

    // 범위 체크
    if (col < 0 || col > 15) col = 0;
    if (row < 0 || row > 1)  row = 0;

    lcd.setCursor(col, row);
    lcd.print(text);

    Serial.println("LCD (" + String(col) + "," + String(row) + "): " + text);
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

// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Serial LCD Ready");
  Serial.println("입력 형식: 열 행 문자열");
  Serial.println("예시: 0 0 Hello World");
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() == 0) return;

    // "열 행 문자열" 파싱
    int firstSpace  = input.indexOf(' ');
    if (firstSpace < 0) { Serial.println("형식 오류"); return; }

    int secondSpace = input.indexOf(' ', firstSpace + 1);
    if (secondSpace < 0) { Serial.println("형식 오류"); return; }

    int col  = input.substring(0, firstSpace).toInt();
    int row  = input.substring(firstSpace + 1, secondSpace).toInt();
    String text = input.substring(secondSpace + 1);

    // 범위 체크
    if (col < 0 || col > 15) col = 0;
    if (row < 0 || row > 1)  row = 0;

    lcd.setCursor(col, row);
    lcd.print(text);

    Serial.println("LCD (" + String(col) + "," + String(row) + "): " + text);
  }
}

*/
