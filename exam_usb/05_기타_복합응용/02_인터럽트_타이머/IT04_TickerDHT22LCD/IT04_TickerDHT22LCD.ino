/*
 * ==================================================================
 * 코드명   : IT04_TickerDHT22LCD
 * 분류     : [자체] 복합 응용 (교재 9장 Ticker + 6-3 DHT22 + 10장 I2C LCD)
 * 구현 기능: Ticker 타이머 인터럽트가 2초마다 플래그를 세우면 loop 에서 DHT22 온습도를 읽어
 *            LCD(1행 온도, 2행 습도)와 시리얼에 표시. 읽기 실패 시 LCD 에 "DHT Error"
 *            ※ DHT 읽기는 수 ms 걸리므로 Ticker 콜백 안이 아니라 loop 에서 (플래그 패턴)
 * 장/주차  : 9장 타이머 인터럽트 + 6장 + 10장 / 복합
 * 출처     : 자체 제작 (참고: CH09_01_TickerLEDBlink(Ticker), CH06_03_DHT22, CH10_04_BH1750LCD)
 * 준비 부품: NodeMCU 1, DHT22 1, I2C LCD 16x2 1
 * 라이브러리: Ticker·Wire(코어 내장), DHT sensor library + Adafruit Unified Sensor, LiquidCrystal I2C
 * 핀 연결  :
 *   | 부품      | 부품 핀   | NodeMCU                     |
 *   |-----------|-----------|-----------------------------|
 *   | DHT22     | DATA      | D7 (GPIO13), VCC=3V3        |
 *   | I2C LCD   | SDA / SCL | D2 (GPIO4) / D1 (GPIO5), VCC=VIN(5V) |
 * 시리얼   : 115200 bps
 * 입력 예시: (없음 — 2초마다 자동)
 * 예상 출력: LCD "Temp: 24.5 C" / "Humi: 40.1 %"
 *            시리얼 "[3] 온도 24.5 C, 습도 40.1 %"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → READ_MS(측정 주기), DHTPin, LCD 주소
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;       // D7 DHT22
#define DHTType DHT22
const unsigned long READ_MS = 2000;   // 측정 주기(ms) — DHT22 는 2000 이상
// ===== [수정 구간 끝] =====

Ticker sensorTimer;          // Ticker 객체
DHT dht(DHTPin, DHTType);
volatile boolean readFlag = true;     // 측정 요청 (처음 한 번 바로 측정)
int readCount = 0;                    // 측정 횟수

// Ticker 콜백: 플래그만 세움
void IRAM_ATTR setReadFlag() {
  readFlag = true;
}

// LCD 한 줄 출력 (공백으로 잔상 제거)
void lcdPrintLine(int row, String text) {
  while (text.length() < 16) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcdPrintLine(0, "DHT22 + Ticker");
  lcdPrintLine(1, "Waiting...");
  sensorTimer.attach_ms(READ_MS, setReadFlag);   // READ_MS 마다 콜백
  Serial.println();
  Serial.println("===== Ticker " + String(READ_MS) + " ms 마다 DHT22 → LCD =====");
  delay(1000);                                   // DHT22 전원 안정화
}

void loop() {
  if (readFlag) {
    readFlag = false;
    readCount++;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      lcdPrintLine(0, "DHT Error");
      lcdPrintLine(1, "Check wiring");
      Serial.println("[" + String(readCount) + "] DHT 센서 읽기 실패 !");
      return;
    }
    lcdPrintLine(0, "Temp: " + String(t, 1) + " C");
    lcdPrintLine(1, "Humi: " + String(h, 1) + " %");
    Serial.println("[" + String(readCount) + "] 온도 " + String(t, 1) + " C, 습도 " + String(h, 1) + " %");
  }
}
