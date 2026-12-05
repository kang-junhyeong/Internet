/*
 * ==================================================================
 * 코드명   : C4_03_UARTSensor_B
 * 분류     : [자체] 12장 UART 보드↔보드 센서 요청/응답 — B 보드(센서 담당, 응답자)
 * 구현 기능: A 가 보낸 요청 한 줄에 센서값으로 응답
 *              TEMP  → "TEMP=24.5"          HUMI → "HUMI=40.1"
 *              LIGHT → "LIGHT=123.3"(BH1750 lux) 또는 "LIGHT=57"(A0 사용 시 %)
 *              ALL   → "ALL=T:24.5,H:40.1,L:123.3"
 *              센서 실패 → "ERR=SENSOR"   모르는 요청 → "ERR=CMD"
 *            요청은 대소문자 무시, 앞뒤 공백 무시. B 시리얼 모니터에 요청/응답 기록.
 * 장/주차  : 12장 시리얼 통신 + 6장 DHT22 + 10장 BH1750 / 12주
 * 출처     : 자체 제작 (DHT: original_code/CH15/CH15-02 교재판, BH1750: CH10-04 raw Wire,
 *            SoftwareSerial: CH13-01 snippet)
 * 준비 부품: NodeMCU 1(B) + 상대 A 1, DHT22 1, BH1750 1 (없으면 가변저항/CdS 를 A0 에)
 * 라이브러리: SoftwareSerial, Wire, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : 링크  B D6(GPIO12, RX) ← A D7(TX) / B D7(GPIO13, TX) → A D6(RX) / GND 공통
 *            DHT22 DATA-D5(GPIO14) ★ 교재 표준 D7 은 링크 TX 와 충돌 → D5 로 이동, VCC-3V, GND
 *            BH1750 SDA-D2, SCL-D1, VCC-3V, GND (주소 0x23)   /  (대안) 가변저항 가운데-A0
 *            상대 스케치: C4_03_UARTSensor_A
 * 시리얼   : 시리얼 모니터 115200 bps / 링크 9600 bps
 * 입력 예시: (A 에서 수신) TEMP   HUMI   LIGHT   ALL   hello
 * 예상 출력: B 창 "[A->B] TEMP → TEMP=24.5" ... "[A->B] HELLO → ERR=CMD"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 링크 속도, USE_BH1750 / [시험 수정 구간: 요청 처리] → 요청 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>
#include <Wire.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define RxPin 12                    // D6 수신 ← A 의 D7
#define TxPin 13                    // D7 송신 → A 의 D6
const long LINK_BAUD = 9600;        // 링크 속도 (A 와 같게)
const int DHTPin = 14;              // D5(GPIO14) DHT22 — D7 은 링크 TX
#define DHTType DHT22
const bool USE_BH1750 = true;       // true: BH1750 lux / false: A0 값을 % 로
byte lightSensorAddress = 0x23;     // BH1750 주소
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);
DHT dht(DHTPin, DHTType);
String linkBuf = "";

// 조도 읽기: BH1750 lux 또는 A0 % (실패 -1)
float readLight() {
  if (!USE_BH1750) return analogRead(A0) * 100.0 / 1023.0;  // 0~100 %
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(0x10);                                          // continuously H-resolution mode
  if (Wire.endTransmission() != 0) return -1;
  if (Wire.requestFrom(lightSensorAddress, (byte)2) < 2) return -1;
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;
}

// ===== [시험 수정 구간: 요청 처리] =====
// 요청 문자열 → 응답 문자열
String makeReply(String req) {
  if (req == "TEMP") {
    float t = dht.readTemperature();
    if (isnan(t)) return "ERR=SENSOR";
    return "TEMP=" + String(t, 1);
  }
  if (req == "HUMI") {
    float h = dht.readHumidity();
    if (isnan(h)) return "ERR=SENSOR";
    return "HUMI=" + String(h, 1);
  }
  if (req == "LIGHT") {
    float l = readLight();
    if (l < 0) return "ERR=SENSOR";
    return "LIGHT=" + String(l, USE_BH1750 ? 1 : 0);
  }
  if (req == "ALL") {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    float l = readLight();
    if (isnan(t) || isnan(h)) return "ERR=SENSOR";
    String s = "ALL=T:" + String(t, 1) + ",H:" + String(h, 1);
    if (l >= 0) s += ",L:" + String(l, USE_BH1750 ? 1 : 0);
    return s;
  }
  return "ERR=CMD";
}
// ===== [요청 처리 끝] =====

// 1회 실행
void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  dht.begin();
  if (USE_BH1750) Wire.begin();   // SDA=D2, SCL=D1
  Serial.println();
  Serial.println("UART 센서 응답자 B 준비 — 요청: TEMP / HUMI / LIGHT / ALL");
}

// 반복: 요청 한 줄 받으면 응답
void loop() {
  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') {
      linkBuf.trim();
      linkBuf.toUpperCase();
      if (linkBuf.length() > 0) {
        String reply = makeReply(linkBuf);
        Serial3.print(reply + "\n");                     // A 로 응답
        Serial.println("[A->B] " + linkBuf + " → " + reply);
      }
      linkBuf = "";
    }
    else if (linkBuf.length() < 100) linkBuf += ch;
  }
}
