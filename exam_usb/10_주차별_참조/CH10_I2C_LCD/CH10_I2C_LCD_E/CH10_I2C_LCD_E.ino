// ================================================================
// 코드명   : CH10_I2C_LCD_E
// 용도     : 시리얼 "문자열 행 열" (1-based) → LCD 출력
//             GetTemp/GetHumi/GetLight 명령 지원 (DHT22+BH1750)
// 원본     : CH10_I2C_LCD.ino 패턴 E (11주차 과제 패턴)
// 수정할곳 : DHTPin(13→12), LCD주소, BH1750_ADDR
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: 1-based 파싱 + 센서 명령 LCD]
// 시험 키워드: "문자열 행 열", "1-based", "GetTemp", "GetLight"
//
// [1. INCLUDE]  #include <Wire.h>
//               #include <LiquidCrystal_I2C.h>
//               #include "DHT.h"
// [2. GLOBAL]   lcd, DHTPin, dht, BH1750_ADDR
// [3. FUNCTION] 없음
// [4. SETUP]    Wire.begin(); lcd.init(); lcd.backlight(); dht.begin();
// [5. LOOP]     input = readStringUntil('\n');
//               cmd = substring(0, f); row = sub(f+1,s).toInt()-1; col = sub(s+1).toInt()-1;
//               lcd.clear(); lcd.setCursor(col, row); lcd.print(...);
//
// [수정 조건] LoRa 수신으로 대체:
//   input = loraData; (loraReceive() 함수 반환값 사용) → 같은 파싱 로직
// [주의] 패턴 A는 "열 행 문자열" 0-based / 패턴 E는 "문자열 행 열" 1-based
//        1-based 보정: row1-1, col1-1 → 0-based setCursor 좌표
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin  = 13;   // D7 (GPIO13) — [수정] D6=12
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
