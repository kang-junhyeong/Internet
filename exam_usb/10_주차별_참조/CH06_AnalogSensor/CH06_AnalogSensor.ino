// CH06_AnalogSensor.ino — 아날로그/온습도/조도 센서 패턴 참조 (6장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ analogRead(A0) → 0~1023 (10비트 ADC, 기준 3.3V)
// ─ ESP8266 아날로그 입력 핀은 A0 하나뿐 (0~1.0V 입력, 분압 주의)
//
// ─ TMP36 온도 센서 (아날로그):
//     voltage = raw * 3.3 / 1023.0        // 전압 계산
//     tempC   = (voltage - 0.5) * 100     // ★ 공식: (V - 0.5) * 100
//     ※ 교재 표현: voltage*100 - 50  (동일 결과)
//
// ─ DHT22 (디지털, 라이브러리 필요):
//     핀: D7 (GPIO13) [교재] 또는 D6 (GPIO12) [14주 강의]
//         → 시험 문제 지시에 따를 것
//     읽기 주기: 최소 2초 (센서 스펙)
//     isnan(h) || isnan(t) 로 실패 체크 필수
//     #include "DHT.h"  — DHT sensor library (Adafruit)
//
// ─ BH1750 조도 센서 (I2C, raw Wire 방법):
//     I2C 주소: 0x23 (ADDR 핀 GND) 또는 0x5C (ADDR 핀 VCC)
//     I2C 핀: SCL=D1(GPIO5), SDA=D2(GPIO4)
//     명령 0x10: Continuously H-Resolution Mode (1 lx 분해능)
//     lux = (hi*256 + lo) / 1.2
//
// ─ 가변저항: A0에 연결, 단순 analogRead
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D1=5, D2=4, D5=14, D6=12, D7=13
// =====================================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: DHT22 온습도 센서 2초마다 읽어 시리얼 출력
//       핀: D7 (GPIO13), 라이브러리: DHT sensor library
// ================================================================

// ===== [시험 수정 구간] =====
#include "DHT.h"
const int DHTPin = 13;    // D7 (교재 기준) — D6(GPIO12)로 바꾸려면 12 로 수정
#define DHTType DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

unsigned long prevMillis = 0;
const long    interval   = 2000; // 2초 (DHT22 최소 샘플링 주기)

void setup() {
  Serial.begin(115200);
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("DHT22 온습도 센서 시작");
}

void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    Serial.print("습도: ");
    Serial.print(h);
    Serial.print(" %  온도: ");
    Serial.print(t);
    Serial.println(" °C");
  }
}

// ================================================================
// 패턴 B (비활성)
// 용도: TMP36 아날로그 온도 센서 — A0 읽어 온도 계산 출력 (1초 주기)
//       배선: TMP36 OUT → A0, VCC=3.3V, GND
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  Serial.println("TMP36 온도 센서 시작");
}

void loop() {
  int   raw     = analogRead(A0);                 // 0 ~ 1023
  float voltage = raw * 3.3 / 1023.0;            // 전압 (V)
  float tempC   = (voltage - 0.5) * 100.0;       // 온도 (°C)
  // ※ 교재 표현: voltage * 100 - 50  (동일)

  Serial.print("ADC raw: "); Serial.print(raw);
  Serial.print("  전압: "); Serial.print(voltage, 3); Serial.print(" V");
  Serial.print("  온도: "); Serial.print(tempC, 1);  Serial.println(" °C");

  delay(1000);
}
*/

// ================================================================
// 패턴 C (비활성)
// 용도: 가변저항 A0 읽어 raw 값 출력 (100ms 주기)
//       배선: 가변저항 중간 단자 → A0, 양쪽 단자 → 3.3V / GND
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  Serial.println("가변저항 analogRead 시작");
}

void loop() {
  int raw = analogRead(A0);  // 0 ~ 1023
  Serial.println("ADC: " + String(raw));
  delay(100);
}
*/

// ================================================================
// 패턴 D (비활성)
// 용도: BH1750 조도 센서 — raw Wire 방법 (라이브러리 없이)
//       I2C 주소 0x23, SCL=D1(GPIO5), SDA=D2(GPIO4)
// ================================================================
/*
#include <Wire.h>

// ===== [시험 수정 구간] =====
#define BH1750_ADDR 0x23  // ADDR 핀 GND 시 0x23, VCC 시 0x5C
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  Wire.begin();             // SDA=D2(GPIO4), SCL=D1(GPIO5) 기본값
  Serial.println("BH1750 조도 센서 시작");

  // 전원 ON 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01);         // Power On
  Wire.endTransmission();
}

void loop() {
  // Continuously H-Resolution Mode 명령 전송
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10);         // 1 lx 분해능, 연속 측정 모드
  Wire.endTransmission();
  delay(180);               // 측정 완료 대기 (최대 180ms)

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    float lux = (hi * 256 + lo) / 1.2;
    Serial.print("조도: ");
    Serial.print(lux, 1);
    Serial.println(" lx");
  } else {
    Serial.println("BH1750 읽기 실패");
  }

  delay(820); // 총 약 1초 주기
}
*/
