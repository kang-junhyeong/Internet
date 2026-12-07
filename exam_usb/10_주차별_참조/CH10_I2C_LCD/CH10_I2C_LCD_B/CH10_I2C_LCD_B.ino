// ============================================================
// CH10 / 패턴 B — LCD 1행 온도, 2행 습도 표시
// [키워드] LCD, DHT22, 2초
// [동작] 시간 확인 → 센서 측정 → LCD 출력
// [배선] LCD D1/D2; DHT22 D4, VCC/GND 및 필요 시 풀업(10kΩ)
// [물리적 배선 — I2C LCD 16×2 (주소 0x27)]
// 뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] 대부분의 I2C LCD 모듈은 5V 필요; SDA/SCL은 3.3V 신호 허용
// [물리적 배선 — DHT22 단품 4핀]
// 격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:
//   1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
//   2번(DATA) → D4(GPIO2)
//   3번(NC)   → 연결 안 함
//   4번(GND)  → GND
// 모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
// [공통] LCD_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LCD_Common.h", "DHT.h"
// GLOBAL: LCD_ADDRESS, DHTPin, DHTType, dht, prevMillis, interval
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); lcd.init(); lcd.backlight(); pinMode(DHTPin, INPUT); dht.begin(); lcd.setCursor(0, 0)
// LOOP: 시간 확인 → 센서 측정 → LCD 출력 (해당 조건문과 처리 부분 복사).
// [수정] 주기 2초 이상, 좌표/출력 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define LCD_ADDRESS 0x27 // [수정] LCD 주소

// ===== [1. INCLUDE] =====
#include "LCD_Common.h"

#include "DHT.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const int DHTPin = 2;  // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
#define DHTType DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
unsigned long prevMillis = 0;
const long    interval   = 2000;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  pinMode(DHTPin, INPUT);
  dht.begin();
  lcd.setCursor(0, 0);
  lcd.print("DHT22 Init...");
}


// ===== [5. LOOP] =====
void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error!");
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(t, 1);
    lcd.print(" C");

    lcd.setCursor(0, 1);
    lcd.print("Humi: ");
    lcd.print(h, 1);
    lcd.print(" %");

    Serial.print("온도: "); Serial.print(t); Serial.print(" °C  습도: ");
    Serial.print(h); Serial.println(" %");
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

#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 2;  // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
#define DHTType DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
unsigned long prevMillis = 0;
const long    interval   = 2000;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  pinMode(DHTPin, INPUT);
  dht.begin();
  lcd.setCursor(0, 0);
  lcd.print("DHT22 Init...");
}

void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error!");
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(t, 1);
    lcd.print(" C");

    lcd.setCursor(0, 1);
    lcd.print("Humi: ");
    lcd.print(h, 1);
    lcd.print(" %");

    Serial.print("온도: "); Serial.print(t); Serial.print(" °C  습도: ");
    Serial.print(h); Serial.println(" %");
  }
}

*/
