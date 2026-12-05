/*
 * ==================================================================
 * 코드명   : CH09_X02_TwoTickers
 * 분류     : [자체] 응용 — 주기가 다른 Ticker 2개 동시 사용 (LED 0.5초 + 센서 2초)
 * 구현 기능: ledTicker.attach_ms(500)  → 콜백에서 LED 반전 (실험 9-1 방식)
 *            sensorTicker.attach(2)    → 플래그만 세우고 loop에서 DHT22 측정·출력
 *            시리얼 "LED OFF" → ledTicker.detach() (깜박임 정지), "LED ON" → 다시 attach_ms
 *            "FAST" / "SLOW" → LED 주기 200ms / 500ms 변경
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 자체 작성 (참고: 교재 실험 9-1, 9-4 Ticker attach/attach_ms/detach)
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1, DHT22 1
 * 라이브러리: Ticker(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND / DHT22 VCC-3V, DATA-D7(GPIO13), GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LED OFF  /  LED ON  /  FAST  /  SLOW
 * 예상 출력: [센서] 온도: 24.5 C, 습도: 40.1 % (LED 토글 횟수: 4)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, LED 주기, 센서 주기
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>
#include <DHT.h>

// ===== [시험 수정 구간] =====
const int ledPin = 14;                 // D5(GPIO14)
#define DHTPIN D7                      // DHT22 DATA (GPIO13)
#define DHTTYPE DHT22
unsigned long ledPeriodMs = 500;       // LED 반전 주기(ms)
const float SENSOR_SEC = 2;            // 센서 측정 주기(초)
// ===== [수정 구간 끝] =====

Ticker ledTicker;      // LED용 Ticker
Ticker sensorTicker;   // 센서용 Ticker
DHT dht(DHTPIN, DHTTYPE);

volatile boolean sensorFlag = false;   // 센서 측정 플래그
volatile unsigned long toggleCount = 0; // LED 반전 횟수

// LED Ticker 콜백: LED 반전 (짧은 작업이라 콜백에서 직접 처리)
void toggleLED() {
  digitalWrite(ledPin, !digitalRead(ledPin));
  toggleCount++;
}

// 센서 Ticker 콜백: 플래그만
void setSensorFlag() {
  sensorFlag = true;
}

// LED Ticker 시작(재시작)
void startLedTicker() {
  ledTicker.detach();                       // 기존 것 정지 후
  ledTicker.attach_ms(ledPeriodMs, toggleLED); // 새 주기로 시작
  Serial.print("LED 깜박임 시작, 주기 ");
  Serial.print(ledPeriodMs);
  Serial.println(" ms");
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  dht.begin();
  startLedTicker();
  sensorTicker.attach(SENSOR_SEC, setSensorFlag);
  Serial.println("명령: LED ON / LED OFF / FAST / SLOW");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "LED OFF") {
      ledTicker.detach();                   // 타이머 종료
      digitalWrite(ledPin, LOW);
      Serial.println("LED 깜박임 정지 (detach)");
    }
    else if (cmd == "LED ON") startLedTicker();
    else if (cmd == "FAST") { ledPeriodMs = 200; startLedTicker(); }
    else if (cmd == "SLOW") { ledPeriodMs = 500; startLedTicker(); }
    else if (cmd.length() > 0) Serial.println("알 수 없는 명령: " + cmd);
  }

  // 2) 센서 측정 (2초마다)
  if (sensorFlag) {
    sensorFlag = false;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      Serial.println("[센서] DHT 읽기 실패!");
    } else {
      Serial.print("[센서] 온도: ");
      Serial.print(t, 1);
      Serial.print(" C, 습도: ");
      Serial.print(h, 1);
      Serial.print(" % (LED 토글 횟수: ");
      Serial.print(toggleCount);
      Serial.println(")");
    }
  }
}
