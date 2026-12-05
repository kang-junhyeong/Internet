/*
 * ==================================================================
 * 코드명   : CH09_X01_TickerDHT22
 * 분류     : [자체] 응용 — Ticker 주기 센서 측정 (9장에는 DHT22가 없음, 6장 센서와 결합)
 * 구현 기능: Ticker가 READ_SEC(기본 2초)마다 readFlag만 세우고, loop에서 DHT22 온도·습도를 읽어 출력.
 *            (DHT 읽기는 약 250ms 걸리고 내부에서 인터럽트를 잠시 막기 때문에 콜백 안에서 읽지 않음)
 *            읽기 실패(NaN) 시 오류 횟수 출력
 * 장/주차  : 9장 타이머 인터럽트 / 10주 (+ DHT22 센서)
 * 출처     : 자체 작성 (참고: 교재 실험 9-1 Ticker attach, 실험 9-6 플래그 패턴)
 * 준비 부품: NodeMCU 1, DHT22(AM2302) 1, (모듈이 아니면 10kΩ 풀업 1)
 * 라이브러리: Ticker(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 VCC-3V, DATA-D7(GPIO13), GND-GND (DATA-VCC 사이 10kΩ, 모듈은 내장)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: [1] 온도: 24.5 C, 습도: 40.1 %
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHT 핀/종류, 측정 주기(초, DHT22는 2초 이상)
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>   // ESP8266 코어 내장 Ticker
#include <DHT.h>      // Adafruit DHT sensor library

// ===== [시험 수정 구간] =====
#define DHTPIN D7         // DHT22 DATA 핀 (GPIO13)
#define DHTTYPE DHT22     // DHT11이면 DHT11
const float READ_SEC = 2; // 측정 주기(초) — DHT22 최소 2초
// ===== [수정 구간 끝] =====

DHT dht(DHTPIN, DHTTYPE); // DHT 객체
Ticker sensorTicker;      // Ticker 객체

volatile boolean readFlag = false;  // Ticker → loop 플래그
unsigned long readCount = 0;        // 측정 횟수
unsigned long errorCount = 0;       // 실패 횟수

// Ticker 콜백: 플래그만 세움
void setReadFlag() {
  readFlag = true;
}

void setup() {
  Serial.begin(115200);
  dht.begin();                                 // DHT 시작
  sensorTicker.attach(READ_SEC, setReadFlag);  // READ_SEC초마다 콜백
  Serial.println("DHT22 주기 측정 시작");
}

void loop() {
  if (readFlag) {
    readFlag = false;
    float h = dht.readHumidity();      // 습도(%)
    float t = dht.readTemperature();   // 온도(C)
    readCount++;

    if (isnan(h) || isnan(t)) {        // 읽기 실패 처리
      errorCount++;
      Serial.print("[");
      Serial.print(readCount);
      Serial.print("] DHT 읽기 실패! (누적 ");
      Serial.print(errorCount);
      Serial.println("회) 배선/풀업 확인");
      return;
    }

    Serial.print("[");
    Serial.print(readCount);
    Serial.print("] 온도: ");
    Serial.print(t, 1);
    Serial.print(" C, 습도: ");
    Serial.print(h, 1);
    Serial.println(" %");
  }
  // 여기서 다른 작업 가능 (측정 때문에 loop가 막히지 않음)
}
