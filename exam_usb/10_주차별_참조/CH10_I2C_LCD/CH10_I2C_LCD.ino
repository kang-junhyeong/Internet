// CH10_I2C_LCD.ino — I2C LCD 제어 패턴 참조 (10장)
// 패턴 A~D: 코드 검토 완료 / 실제 하드웨어 검증 필요
// 패턴 E [추가]: 11주차 과제 기반 — "문자열 행 열" 1-based 파싱 + GetLight/GetTemp/GetHumi / 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ I2C 핀: SCL=D1(GPIO5), SDA=D2(GPIO4)
//   Wire.begin() 호출 시 위 핀이 기본값으로 사용됨
//
// ─ LCD I2C 주소: 0x27 (일반적) / 안 되면 0x3F 시도
//   모듈 크기: 16x2 (16컬럼, 2행)
//   라이브러리: LiquidCrystal_I2C
//     lcd.init()       — 초기화
//     lcd.backlight()  — 백라이트 ON
//     lcd.noBacklight()— 백라이트 OFF
//     lcd.setCursor(col, row)  — col 0~15, row 0~1
//     lcd.print("text")
//     lcd.clear()      — 화면 지우기
//
// ─ BH1750 조도 센서 I2C 주소: 0x23 (raw Wire, CH06 참조)
//
// ─ I2C 스캐너 (주소 모를 때):
//     Wire.beginTransmission(addr);
//     if (Wire.endTransmission() == 0) → 장치 발견
//     addr 0x01~0x7F 순서로 반복 스캔
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D1=5(SCL), D2=4(SDA), D7=13(DHT22)
// =====================================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 시리얼 입력 "열 행 문자열" 형식으로 LCD에 텍스트 표시
//       입력 예: "0 0 Hello World"  → (0,0)에 "Hello World"
//               "5 1 IoT"          → (5,1)에 "IoT"
//       시리얼 모니터: 115200, Newline
// ================================================================

// ===== [시험 수정 구간] =====
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2); // 주소 0x27, 16컬럼 2행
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

// ================================================================
// 패턴 B (비활성)
// 용도: DHT22 온습도 → LCD 표시 (2초 갱신)
//       DHT22 핀: D7 (GPIO13) [교재 기준]
//       LCD 0x27, 1행=온도, 2행=습도
// ================================================================
/*
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin = 13; // D7 (GPIO13)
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

// ================================================================
// 패턴 C (비활성)
// 용도: BH1750 조도 → LCD 표시 (raw Wire, 라이브러리 없이)
//       I2C 주소 0x23, 약 1초 주기
// ================================================================
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define BH1750_ADDR 0x23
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

// ================================================================
// 패턴 E (비활성) [11주차 과제 패턴]
// 용도: 시리얼 입력 "문자열 행 열" 형식으로 LCD에 텍스트 표시
//       행·열은 1-based (1~2행, 1~16열) → LCD setCursor에서 -1 보정
//       GetLight / GetTemp / GetHumi 명령 → 센서 읽어 출력
//       입력 예: "Hello 1 1"      → (0,0)에 "Hello"
//               "IoT 2 5"        → (4,1)에 "IoT"
//               "GetTemp 1 1"    → (0,0)에 온도값
//               "GetHumi 2 1"    → (0,1)에 습도값
//               "GetLight 1 8"   → (7,0)에 조도값
// 시리얼 모니터: 115200, Newline
// 인터넷 의존: 없음
// ─ 11주차 원본은 MQTT 토픽 수신으로 동작 → 시험장 불가
//   본 패턴은 동일 파싱 로직을 시리얼 입력으로 변환한 버전
// ─ 패턴 A와 차이:
//     패턴 A: "열 행 문자열" 0-based  (열·행 먼저)
//     패턴 E: "문자열 행 열" 1-based  (문자열 먼저, 1-based 보정)
// ================================================================
/*
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin  = 13;   // D7 (GPIO13) — DHT22
#define DHTType DHT22
#define BH1750_ADDR 0x23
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


// ================================================================
// 패턴 D (비활성)
// 용도: Ticker 1초마다 count++ → LCD 갱신 (인터럽트 기반 타이머)
//       Ticker 라이브러리 — ESP8266 코어 내장
//       ISR 안에서 LCD·Serial 직접 호출 금지 → 플래그 방식 사용
// ================================================================
/*
#include <Ticker.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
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
