// ============================================================
// CH10 / 패턴 E — 문자/센서 값을 1-based 좌표에 표시
// [키워드] LCD, 문자열 행 열, GetTemp, GetHumi, GetLight
// [동작] 입력 → 명령/행/열 파싱 → 센서 또는 문자 출력
// [배선] LCD/BH1750 D1/D2; DHT22 D4; 공통 GND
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
// [물리적 배선 — DHT22 단품 4핀]
// 격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:
//   1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
//   2번(DATA) → D4(GPIO2)
//   3번(NC)   → 연결 안 함
//   4번(GND)  → GND
// 모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
// [공통] LCD_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LCD_Common.h", <Wire.h>, "DHT.h"
// GLOBAL: LCD_ADDRESS, DHTPin, DHTType, BH1750_ADDR, dht
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Wire.begin(); lcd.init(); lcd.backlight(); pinMode(DHTPin, INPUT); dht.begin()
// LOOP: 입력 → 명령/행/열 파싱 → 센서 또는 문자 출력 (해당 조건문과 처리 부분 복사).
// [수정] 원본은 첫 공백 기준이라 공백 포함 문자열은 lastIndexOf로 수정 필요. BH1750 무한 대기 주의.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define LCD_ADDRESS 0x27 // [수정] LCD 주소

// ===== [1. INCLUDE] =====
#include "LCD_Common.h"

#include <Wire.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const int DHTPin  = 2;    // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
#define DHTType DHT22
#define BH1750_ADDR 0x23  // [수정] ADDR핀 VCC → 0x5C
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Wire.begin();           // I2C SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();
  lcd.print("Serial LCD Ready");
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("입력 형식: 문자열 행 열 (1-based)");
  Serial.println("예시: Hello 1 1  /  GetTemp 2 1  /  GetHumi 1 8  /  GetLight 2 1");
}


// ===== [5. LOOP] =====
void loop() {
  if (!Serial.available()) return;
  String input = Serial.readStringUntil('\n');
  input.trim();
  if (input.length() == 0) return;

  // "문자열 행 열" 파싱
  int fstBlank = input.indexOf(' ');
  int sndBlank = input.indexOf(' ', fstBlank + 1);
  if (fstBlank < 0 || sndBlank < 0) { Serial.println("형식 오류: 문자열 행 열"); return; }

  String cmd  = input.substring(0, fstBlank);
  int row1    = input.substring(fstBlank + 1, sndBlank).toInt();  // 1-based
  int col1    = input.substring(sndBlank + 1).toInt();            // 1-based

  // 1-based → 0-based 보정
  int targetRow = (row1 >= 1) ? (row1 - 1) : 0;
  int targetCol = (col1 >= 1) ? (col1 - 1) : 0;
  if (targetRow > 1)  targetRow = 1;
  if (targetCol > 15) targetCol = 15;

  lcd.clear();
  lcd.setCursor(targetCol, targetRow);

  if (cmd == "GetLight") {
    // BH1750 조도 읽기 (raw Wire)
    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x10);  // Continuously H-Resolution
    Wire.endTransmission();
    delay(180);
    Wire.requestFrom(BH1750_ADDR, 2);
    while (Wire.available() < 2);
    float lux = (Wire.read() * 256 + Wire.read()) / 1.2;
    lcd.print(String(lux, 1));
    Serial.println("조도: " + String(lux, 1) + " lx");

  } else if (cmd == "GetTemp") {
    float t = dht.readTemperature();
    if (isnan(t)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(t, 1));
    Serial.println("온도: " + String(t, 1) + " C");

  } else if (cmd == "GetHumi") {
    float h = dht.readHumidity();
    if (isnan(h)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(h, 1));
    Serial.println("습도: " + String(h, 1) + " %");

  } else {
    lcd.print(cmd);
    Serial.println("LCD(" + String(targetCol) + "," + String(targetRow) + "): " + cmd);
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

#include <Wire.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin  = 2;    // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
#define DHTType DHT22
#define BH1750_ADDR 0x23  // [수정] ADDR핀 VCC → 0x5C
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

void setup() {
  Serial.begin(115200);
  Wire.begin();           // I2C SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();
  lcd.print("Serial LCD Ready");
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("입력 형식: 문자열 행 열 (1-based)");
  Serial.println("예시: Hello 1 1  /  GetTemp 2 1  /  GetHumi 1 8  /  GetLight 2 1");
}

void loop() {
  if (!Serial.available()) return;
  String input = Serial.readStringUntil('\n');
  input.trim();
  if (input.length() == 0) return;

  // "문자열 행 열" 파싱
  int fstBlank = input.indexOf(' ');
  int sndBlank = input.indexOf(' ', fstBlank + 1);
  if (fstBlank < 0 || sndBlank < 0) { Serial.println("형식 오류: 문자열 행 열"); return; }

  String cmd  = input.substring(0, fstBlank);
  int row1    = input.substring(fstBlank + 1, sndBlank).toInt();  // 1-based
  int col1    = input.substring(sndBlank + 1).toInt();            // 1-based

  // 1-based → 0-based 보정
  int targetRow = (row1 >= 1) ? (row1 - 1) : 0;
  int targetCol = (col1 >= 1) ? (col1 - 1) : 0;
  if (targetRow > 1)  targetRow = 1;
  if (targetCol > 15) targetCol = 15;

  lcd.clear();
  lcd.setCursor(targetCol, targetRow);

  if (cmd == "GetLight") {
    // BH1750 조도 읽기 (raw Wire)
    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x10);  // Continuously H-Resolution
    Wire.endTransmission();
    delay(180);
    Wire.requestFrom(BH1750_ADDR, 2);
    while (Wire.available() < 2);
    float lux = (Wire.read() * 256 + Wire.read()) / 1.2;
    lcd.print(String(lux, 1));
    Serial.println("조도: " + String(lux, 1) + " lx");

  } else if (cmd == "GetTemp") {
    float t = dht.readTemperature();
    if (isnan(t)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(t, 1));
    Serial.println("온도: " + String(t, 1) + " C");

  } else if (cmd == "GetHumi") {
    float h = dht.readHumidity();
    if (isnan(h)) { lcd.print("Err"); Serial.println("DHT 오류"); return; }
    lcd.print(String(h, 1));
    Serial.println("습도: " + String(h, 1) + " %");

  } else {
    lcd.print(cmd);
    Serial.println("LCD(" + String(targetCol) + "," + String(targetRow) + "): " + cmd);
  }
}

*/
