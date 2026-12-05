/*
 * ==================================================================
 * 코드명   : T06_X2_Serial_LCD
 * 분류     : [자체] 과제 6주 응용 — 측정값을 Gauge 대신 I2C 문자 LCD에 표시
 * 구현 기능: 시리얼 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 → 측정값을 LCD와 시리얼에 표시.
 *              dhtTemp     → 1행 "SENSOR: dhtTemp" 2행 "VALUE : 24.5°C"
 *              dhtTempHumi → 1행 "T:24.5°C" 2행 "H:40.1%"
 *            ('°'는 LCD 문자코드 223 사용)
 * 장/주차  : 6장 + 10장 I2C LCD / 과제 6주 응용 (과제 13주 LCD 표시 형식 참고)
 * 출처     : survey/TASKS.md 6.png·13.png, 02_교재_강의_기본실습/CH10_I2C_LCD
 * 준비 부품: NodeMCU 1, DHT22 1, TMP36 1, I2C LCD 16x2(0x27)
 * 라이브러리: Wire, LiquidCrystal I2C, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : LCD SCL-D1(GPIO5), SDA-D2(GPIO4), VCC-5V(Vin), GND / DHT22 DATA-D7(GPIO13) / TMP36 Vout-A0
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: dhtTempHumi
 * 예상 출력: LCD "T:24.50" + "°C" / "H:40.10%"  , 시리얼 동일 값
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 핀, 명령 문자열
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;       // D7
#define DHTType DHT22
const int tmp36TempPin = A0;
const float VREF = 3.3;
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// TMP36 온도 읽기 (교수님 변환식)
float readTmp36() {
  return analogRead(tmp36TempPin) * VREF / 1023.0 * 100 - 50;
}

// LCD 2줄 표시 (degree=true 면 끝에 °C 붙임)
void lcdShow(String line1, String line2, boolean degree) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(line1);
  lcd.setCursor(0, 1); lcd.print(line2);
  if (degree) { lcd.print((char)223); lcd.print("C"); }
}

// ===== [시험 수정 구간: 명령 처리] =====
void processCommand(String cmd) {
  if (cmd.equalsIgnoreCase("tmp36Temp")) {
    float tc = readTmp36();
    Serial.println("[TMP36 온도] " + String(tc) + " *C");
    lcdShow("SENSOR: tmp36", "VALUE : " + String(tc, 1), true);
    return;
  }
  boolean isT = cmd.equalsIgnoreCase("dhtTemp");
  boolean isH = cmd.equalsIgnoreCase("dhtHumi");
  boolean isTH = cmd.equalsIgnoreCase("dhtTempHumi");
  if (!isT && !isH && !isTH) { Serial.println("명령: dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp"); return; }

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("DHT 센서 읽기 실패 !"); lcdShow("DHT22 ERROR", "check wiring", false); return; }

  if (isT)  { Serial.println("[DHT 온도] " + String(t) + " *C"); lcdShow("SENSOR: dhtTemp", "VALUE : " + String(t, 1), true); }
  if (isH)  { Serial.println("[DHT 습도] " + String(h) + " %");  lcdShow("SENSOR: dhtHumi", "VALUE : " + String(h, 1) + "%", false); }
  if (isTH) {
    Serial.println("[DHT 온도] " + String(t) + " *C, [DHT 습도] " + String(h) + " %");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("T:" + String(t, 1)); lcd.print((char)223); lcd.print("C");
    lcd.setCursor(0, 1); lcd.print("H:" + String(h, 1) + "%");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcdShow("DHT22/TMP36", "Send command", false);
  Serial.println("\ndhtTemp / dhtHumi / dhtTempHumi / tmp36Temp");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) { Serial.println("> " + cmd); processCommand(cmd); }
  }
}
