/*
 * ==================================================================
 * 코드명   : T06_B_Serial
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 6주를 MQTT 대신 시리얼 모니터 입출력으로 (오프라인판)
 * 구현 기능: 시리얼에 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 입력 →
 *            "[Gauge1 DHT 온도] 24.50", "[Gauge2 DHT 습도] 40.10", "[Gauge3 TMP36 온도] 23.80" 형식으로 출력.
 *            대소문자 구분 안 함(dhttemp 도 가능). 숫자 단축키 1~4 도 허용.
 *            TMP36_LITERAL=true 면 원문 글자 그대로 tmp36Temp 때 DHT 습도도 출력.
 * 장/주차  : 6장 아날로그 입력 / 과제 6주
 * 출처     : survey/TASKS.md 6.png, original_code/CH06/CH06-04_DHT22_SerialMonitor_book.txt, CH06-01_TMP36_lec.txt
 * 준비 부품: NodeMCU 1, DHT22 1, TMP36 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / TMP36 1번-3V3, 2번-A0, 3번-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp / 1 / 2 / 3 / 4
 * 예상 출력: > dhtTempHumi → [Gauge1 DHT 온도] 24.50 *C → [Gauge2 DHT 습도] 40.10 %
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 명령 문자열, TMP36_LITERAL, VREF
 * 원본 대비: 과제 원문의 MQTT 입력·Gauge 출력 → Serial 입출력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 13;       // D7
#define DHTType DHT22
const int tmp36TempPin = A0;
const float VREF = 3.3;
const String CMD_DHT_TEMP = "dhtTemp";
const String CMD_DHT_HUMI = "dhtHumi";
const String CMD_DHT_TEMPHUMI = "dhtTempHumi";
const String CMD_TMP36_TEMP = "tmp36Temp";
const boolean TMP36_LITERAL = false;
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// TMP36 온도 읽기 (교수님 변환식)
float readTmp36() {
  int getTempC = analogRead(tmp36TempPin);
  float voltage = getTempC * VREF / 1023.0;
  return voltage * 100 - 50;
}

// ===== [시험 수정 구간: 명령 처리] =====
void processCommand(String cmd) {
  if (cmd == "1") cmd = CMD_DHT_TEMP;            // 숫자 단축키
  else if (cmd == "2") cmd = CMD_DHT_HUMI;
  else if (cmd == "3") cmd = CMD_DHT_TEMPHUMI;
  else if (cmd == "4") cmd = CMD_TMP36_TEMP;

  boolean isTmp = cmd.equalsIgnoreCase(CMD_TMP36_TEMP);
  boolean wantT = cmd.equalsIgnoreCase(CMD_DHT_TEMP) || cmd.equalsIgnoreCase(CMD_DHT_TEMPHUMI);
  boolean wantH = cmd.equalsIgnoreCase(CMD_DHT_HUMI) || cmd.equalsIgnoreCase(CMD_DHT_TEMPHUMI) || (isTmp && TMP36_LITERAL);

  if (isTmp) Serial.println("[Gauge3 TMP36 온도] " + String(readTmp36()) + " *C");
  if (!isTmp && !wantT && !wantH) {
    Serial.println("명령: dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp (또는 1~4)");
    return;
  }
  if (!wantT && !wantH) return;

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
  if (wantT) Serial.println("[Gauge1 DHT 온도] " + String(t) + " *C");
  if (wantH) Serial.println("[Gauge2 DHT 습도] " + String(h) + " %");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("\n=== 과제 6주 시리얼판 ===");
  Serial.println("dhtTemp(1) / dhtHumi(2) / dhtTempHumi(3) / tmp36Temp(4)  (줄 끝 '새 줄')");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      processCommand(cmd);
    }
  }
}
