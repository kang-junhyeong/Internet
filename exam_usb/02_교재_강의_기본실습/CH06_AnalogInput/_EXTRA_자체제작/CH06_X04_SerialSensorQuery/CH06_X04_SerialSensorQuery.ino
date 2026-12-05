/*
 * ==================================================================
 * 코드명   : CH06_X04_SerialSensorQuery
 * 분류     : [자체] 보충 — 과제 6주(MQTT DHT22 모니터링)의 MQTT 없는 시리얼 버전
 * 구현 기능: 시리얼 명령 문자열을 받아 요청한 센서 값만 응답
 *            TEMP 또는 dhtTemp        → DHT22 온도
 *            HUMI 또는 dhtHumi        → DHT22 습도
 *            ALL  또는 dhtTempHumi    → DHT22 온도+습도
 *            TMP36 또는 tmp36Temp     → TMP36 온도 (과제 원문 "온도 값과 습도 값"은 복사 오류로 보고 TMP36 온도만)
 *            HELP                     → 명령 목록
 *            (대소문자 구분 없음, 앞뒤 공백·\r 무시)
 * 장/주차  : 6장 아날로그 입력 / 과제 6주 (task/6.png)
 * 출처     : 자체 제작 (CH06_04_DHT22_SerialMonitor 의 메뉴 구조 + 과제 6주 명령어)
 * 준비 부품: NodeMCU 1, DHT22 1, TMP36 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1-3V, 2(DATA)-D7(GPIO13), 4-GND / TMP36 1-3V, 2-A0, 3-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 권장 (line ending 없음이면 1초 후 처리)
 * 입력 예시: dhtTemp  /  HUMI  /  dhtTempHumi  /  tmp36Temp  /  ALL
 * 예상 출력: >> dhtTemp
 *            dhtTemp=24.80
 *            >> dhtTempHumi
 *            dhtTemp=24.80,dhtHumi=45.20
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 타입 / [시험 수정 구간: 명령 처리] → 명령어·응답 형식
 *            LoRa/BT 로 바꿀 때: Serial.readStringUntil 대신 수신 문자열을 handleCommand() 에 넘기면 됨
 * 원본 대비: 해당 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 13;        // D7 (GPIO13)
#define DHTType DHT22         // DHT11 이면 DHT11
const int tmp36TempPin = A0;  // TMP36 출력
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성

// 센서 초기화 및 명령 목록 출력
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(1000); // line ending 없음일 때 1초 후 처리
  dht.begin();
  Serial.println();
  printHelp();
}

// 시리얼 한 줄 수신 → 명령 처리
void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim(); // \r, 공백 제거
    if (rcvString.length() > 0) {
      Serial.println(">> " + rcvString);
      handleCommand(rcvString);
    }
  }
}

// 명령 문자열에 따라 센서 값 응답
void handleCommand(String cmd) {
  String c = cmd;
  c.toUpperCase(); // 대소문자 무시 비교용

  // ===== [시험 수정 구간: 명령 처리] =====
  if (c == "TEMP" || c == "DHTTEMP") {
    float t = dht.readTemperature();
    if (isnan(t)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    Serial.println("dhtTemp=" + String(t));
  } else if (c == "HUMI" || c == "DHTHUMI") {
    float h = dht.readHumidity();
    if (isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    Serial.println("dhtHumi=" + String(h));
  } else if (c == "ALL" || c == "DHTTEMPHUMI") {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    Serial.println("dhtTemp=" + String(t) + ",dhtHumi=" + String(h));
  } else if (c == "TMP36" || c == "TMP36TEMP") {
    Serial.println("tmp36Temp=" + String(readTMP36()));
  } else if (c == "HELP") {
    printHelp();
  } else {
    Serial.println("알 수 없는 명령: " + cmd + "  (HELP 입력)");
  }
  // ===== [수정 구간 끝] =====
}

// TMP36 온도 환산 (교재 공식)
float readTMP36() {
  int getTempC = analogRead(tmp36TempPin);
  float voltage = getTempC * 3.3 / 1023.0;
  return voltage * 100 - 50;
}

// 명령 목록 출력
void printHelp() {
  Serial.println("==============================================");
  Serial.println(" TEMP  / dhtTemp      : DHT22 온도");
  Serial.println(" HUMI  / dhtHumi      : DHT22 습도");
  Serial.println(" ALL   / dhtTempHumi  : DHT22 온도+습도");
  Serial.println(" TMP36 / tmp36Temp    : TMP36 온도");
  Serial.println(" HELP                 : 이 목록");
  Serial.println("==============================================");
}
