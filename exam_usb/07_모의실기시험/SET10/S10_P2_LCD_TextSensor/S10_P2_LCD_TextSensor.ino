/*
 * ==================================================================
 * 코드명   : S10_P2_LCD_TextSensor
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET10 문제2 [과제 변형] (과제 12주(1) MQTT → 시리얼)
 * 구현 기능: 시리얼 입력 "문자열 행 열" → LCD 의 (행, 열) 위치에 문자열 표시 (행 1~2, 열 1~16)
 *            특수 문자열: GetLight → 조도(lx), GetTemp → DHT22 온도(°C), GetHumi → DHT22 습도(%)
 *            CLEAR → LCD 지우기.  문자열 안에 공백 허용(마지막 두 단어를 행·열로 해석)
 *            열 0 은 1 로 처리(과제 예시 "GetLight 1 0" 대응), 범위 밖이면 "범위 오류"
 * 장/주차  : 10장 I2C(LCD, BH1750) + 6장 DHT22 / 과제 12주(1) (task/12.png)
 * 출처     : survey/TASKS.md 12.png 전사(포맷 "문자열 행(1~2) 열(1~16)", 예 koreatech 1 2),
 *            교재 10장 LCD·BH1750 raw Wire(0x23, 0x10, /1.2), 교재 6장 DHT22
 * 준비 부품: NodeMCU 1, I2C 문자 LCD 16x2 1, BH1750 1, DHT22 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : I2C 공유 — LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND / BH1750 SCL-D1, SDA-D2, ADD-GND, VCC-3V3
 *            DHT22 DATA-D7(GPIO13) (+10kΩ 풀업, 모듈형은 내장), VCC-3V3, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: koreatech 1 2  /  GetLight 2 1  /  GetTemp 2 9  /  GetHumi 1 12  /  CLEAR
 * 예상 출력:
 *   > koreatech 1 2   → "koreatech" 를 1행 2열에 표시
 *   > GetLight 2 1    → 조도 345 lx → "345lx" 를 2행 1열에 표시
 *   > GetTemp 2 9     → 온도 24.5 C → "24.5°C" 를 2행 9열에 표시
 *   > hello 3 1       → 범위 오류: 행 1~2, 열 1~16
 *   LCD:  1행 " koreatech      "   2행 "345lx   24.5°C  "
 * 인터넷   : 불필요 (원 과제의 MQTT Text Input → 시리얼 입력으로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → DHT 핀/종류, LCD·BH1750 주소, 특수 명령 이름
 * 원본 대비: 해당 없음(자체 작성). 과제 원문의 MQTT 부분만 시리얼로 대체.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define DHTPin  D7               // DHT22 DATA (GPIO13)
#define DHTType DHT22
#define lcdAddress 0x27
byte lightSensorAddress = 0x23;  // BH1750 (ADD=GND)
byte lightSensorCmd = 0x10;      // continuously H-resolution mode
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(lcdAddress, 16, 2);
DHT dht(DHTPin, DHTType);

// BH1750 조도 읽기 (실패 -1)
float readLux() {
  Wire.requestFrom(lightSensorAddress, (byte)2);
  if (Wire.available() < 2) return -1;
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;
}

// 문자열이 정수(숫자만)인지
bool isInteger(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  lcd.init();
  lcd.backlight();
  dht.begin();
  Wire.beginTransmission(lightSensorAddress);    // 조도센서 측정 모드 설정
  Wire.write(lightSensorCmd);
  Wire.endTransmission();
  Serial.println();
  Serial.println("입력 형식: 문자열 행(1~2) 열(1~16)  예) koreatech 1 2 / GetLight 1 1 / GetTemp 2 3 / GetHumi 2 10 / CLEAR");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) processLine(line);
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// "문자열 행 열" 해석 후 LCD 표시
void processLine(String line) {
  Serial.println("> " + line);
  if (line.equalsIgnoreCase("CLEAR")) {
    lcd.clear();
    Serial.println("LCD 지움");
    return;
  }
  // 마지막 공백 2개로 분리: text | row | col
  int p2 = line.lastIndexOf(' ');
  if (p2 < 0) { Serial.println("형식 오류: 문자열 행 열"); return; }
  int p1 = line.lastIndexOf(' ', p2 - 1);
  if (p1 < 0) { Serial.println("형식 오류: 문자열 행 열"); return; }
  String text   = line.substring(0, p1);
  String rowStr = line.substring(p1 + 1, p2);
  String colStr = line.substring(p2 + 1);
  text.trim();
  rowStr.trim();
  if (text.length() == 0 || !isInteger(rowStr) || !isInteger(colStr)) {
    Serial.println("형식 오류: 문자열 행 열 (행·열은 숫자)");
    return;
  }
  int row = rowStr.toInt();
  int col = colStr.toInt();
  if (col == 0) col = 1;                        // 과제 예시 "GetLight 1 0" → 1열로 처리
  if (row < 1 || row > 2 || col > 16) {
    Serial.println("범위 오류: 행 1~2, 열 1~16");
    return;
  }

  String shown = text;                          // LCD 에 실제로 쓸 문자열
  bool degree = false;                          // 온도면 '°' 문자 추가
  if (text.equalsIgnoreCase("GetLight")) {
    float lux = readLux();
    if (lux < 0) { Serial.println("조도센서 읽기 실패"); return; }
    shown = String((int)lux) + "lx";
    Serial.println("조도 " + String(lux, 1) + " lx");
  } else if (text.equalsIgnoreCase("GetTemp")) {
    float t = dht.readTemperature();
    if (isnan(t)) { Serial.println("DHT22 읽기 실패 (2초 후 다시)"); return; }
    shown = String(t, 1);
    degree = true;
    Serial.println("온도 " + String(t, 1) + " C");
  } else if (text.equalsIgnoreCase("GetHumi")) {
    float h = dht.readHumidity();
    if (isnan(h)) { Serial.println("DHT22 읽기 실패 (2초 후 다시)"); return; }
    shown = String(h, 1) + "%";
    Serial.println("습도 " + String(h, 1) + " %");
  }

  int room = 16 - (col - 1);                    // 그 열부터 남은 칸 수
  if (degree) room -= 2;                        // "°C" 두 칸 확보
  if (room < 1) { Serial.println("범위 오류: 그 열에서는 표시할 칸이 부족"); return; }
  if ((int)shown.length() > room) shown = shown.substring(0, room);   // 넘치면 자름
  lcd.setCursor(col - 1, row - 1);              // setCursor(열, 행) — 0부터
  lcd.print(shown);
  if (degree) {
    lcd.print((char)223);                       // LCD 문자표의 '°'
    lcd.print("C");
  }
  Serial.println("\"" + shown + (degree ? "°C" : "") + "\" 를 " + String(row) + "행 " + String(col) + "열에 표시");
}
// ===== [명령 처리 끝] =====
