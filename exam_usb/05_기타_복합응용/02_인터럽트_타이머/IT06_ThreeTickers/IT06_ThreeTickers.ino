/*
 * ==================================================================
 * 코드명   : IT06_ThreeTickers
 * 분류     : [자체] 복합 응용 (교재 9장 Ticker 여러 개 동시 사용)
 * 구현 기능: 서로 다른 주기의 Ticker 3개를 동시에 사용
 *            ① ledTimer    0.5초 : LED 토글 (콜백에서 직접 digitalWrite — 짧은 작업)
 *            ② sensorTimer 3초   : 측정 플래그 → loop 에서 DHT22 온습도 + 가변저항(A0) 읽기
 *            ③ statusTimer 1초   : 상태 플래그 → loop 에서 경과시간/LED상태/최근 측정값 시리얼 출력
 *            시리얼 LED 숫자(ms) → LED 깜빡임 주기 변경 (예: LED 200)
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 자체 제작 (참고: CH09_01_TickerLEDBlink, _EXTRA_ CH09_X02_TwoTickers 아이디어)
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1, DHT22 1, 가변저항 1
 * 라이브러리: Ticker(코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  :
 *   | 부품      | 부품 핀 | NodeMCU                 |
 *   |-----------|---------|-------------------------|
 *   | LED       | + / -   | D5 (GPIO14) -220Ω / GND |
 *   | DHT22     | DATA    | D7 (GPIO13), VCC=3V3    |
 *   | 가변저항  | 가운데  | A0 (양 끝 3V3/GND)      |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LED 200
 * 예상 출력: [상태]   5 s | LED=ON  | 토글 10회 | T=24.5C H=40.1% POT=512 | 측정 1회
 *            [측정] T=24.5C H=40.1% POT=512
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED_MS, SENSOR_MS, STATUS_MS, 핀
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h"
#include "DHT.h"

// ===== [시험 수정 구간] =====
const int ledPin = 14;       // D5 LED
const int DHTPin = 13;       // D7 DHT22
#define DHTType DHT22
const int varRPin = 0;       // A0 가변저항
unsigned long LED_MS = 500;            // LED 토글 주기(ms)
const unsigned long SENSOR_MS = 3000;  // 측정 주기(ms)
const unsigned long STATUS_MS = 1000;  // 상태 출력 주기(ms)
// ===== [수정 구간 끝] =====

Ticker ledTimer;             // ① LED
Ticker sensorTimer;          // ② 센서
Ticker statusTimer;          // ③ 상태
DHT dht(DHTPin, DHTType);

volatile boolean ledState = false;
volatile unsigned long toggleCount = 0;
volatile boolean sensorFlag = false;
volatile boolean statusFlag = false;

float lastT = NAN, lastH = NAN;   // 최근 측정값
int lastPot = 0;
int sensorCount = 0;

// ① LED 토글 (짧은 작업이라 콜백에서 직접)
void IRAM_ATTR ledToggle() {
  ledState = !ledState;
  digitalWrite(ledPin, ledState);
  toggleCount++;
}

// ② 측정 요청 플래그
void IRAM_ATTR sensorTick() {
  sensorFlag = true;
}

// ③ 상태 출력 요청 플래그
void IRAM_ATTR statusTick() {
  statusFlag = true;
}

// 측정값 문자열
String sensorString() {
  String s;
  if (isnan(lastT)) s = "T=--.-C H=--.-%";
  else s = "T=" + String(lastT, 1) + "C H=" + String(lastH, 1) + "%";
  return s + " POT=" + String(lastPot);
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  dht.begin();

  ledTimer.attach_ms(LED_MS, ledToggle);
  sensorTimer.attach_ms(SENSOR_MS, sensorTick);
  statusTimer.attach_ms(STATUS_MS, statusTick);

  Serial.println();
  Serial.println("===== Ticker 3개: LED " + String(LED_MS) + "ms / 센서 " + String(SENSOR_MS)
                 + "ms / 상태 " + String(STATUS_MS) + "ms =====");
  Serial.println("명령: LED 숫자(ms) → 깜빡임 주기 변경");
}

void loop() {
  // ② 센서 측정 (시간이 걸리는 작업은 loop 에서)
  if (sensorFlag) {
    sensorFlag = false;
    sensorCount++;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) { lastT = t; lastH = h; }
    else Serial.println("[측정] DHT22 읽기 실패");
    lastPot = analogRead(varRPin);
    Serial.println("[측정] " + sensorString());
  }

  // ③ 상태 출력
  if (statusFlag) {
    statusFlag = false;
    char buf[12];
    sprintf(buf, "%4lu s", millis() / 1000);
    Serial.println("[상태] " + String(buf) + " | LED=" + String(ledState ? "ON " : "OFF")
                   + " | 토글 " + String(toggleCount) + "회 | " + sensorString()
                   + " | 측정 " + String(sensorCount) + "회");
  }

  // 시리얼: LED 주기 변경
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString.startsWith("LED ") && rcvString.substring(4).toInt() >= 50) {
      LED_MS = rcvString.substring(4).toInt();
      ledTimer.detach();
      ledTimer.attach_ms(LED_MS, ledToggle);
      Serial.println("LED 주기 변경 → " + String(LED_MS) + " ms");
    } else if (rcvString.length() > 0) {
      Serial.println("명령: LED 숫자(50 이상, ms)");
    }
  }
}
