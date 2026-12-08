// ============================================================
// CH06_AnalogSensor — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: DHT22, 온도, 습도, 2초 → CH06_AnalogSensor_A/CH06_AnalogSensor_A.ino
// B: TMP36, A0, 온도 → CH06_AnalogSensor_B/CH06_AnalogSensor_B.ino
// C: 가변저항, ADC, A0 → CH06_AnalogSensor_C/CH06_AnalogSensor_C.ino
// D: BH1750, 조도, I2C → CH06_AnalogSensor_D/CH06_AnalogSensor_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// [실행 방법] 각 패턴 폴더 참조 (CH06_AnalogSensor_A / B / C / D)
// ============================================================

#include "DHT.h"
const int DHTPin = 2;     // D4 (GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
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

// ============================================================
// [기능 조립 가이드: TMP36 아날로그 온도 센서]
// 시험 키워드: "TMP36", "analogRead", "A0", "온도", "voltage"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   없음
// [3. FUNCTION] 없음
// [4. SETUP]    Serial.begin(115200);
// [5. LOOP]     int raw = analogRead(A0);         // 0~1023
//               float voltage = raw * 3.3 / 1023.0;
//               float tempC = (voltage - 0.5) * 100.0;  // ★ 공식
//               // 교재 표현: voltage*100 - 50  (동일)
//               delay(1000);
//
// [수정 조건] 서보 각도 계산으로 대체:
//   int pos = map(raw, 0, 1023, 0, 180);
// [주의] ESP8266 A0 입력 범위 0~1.0V
//        NodeMCU 보드 내장 분압 → 3.3V 직접 연결 가능 (보드 확인 필요)
//        ESP8266 아날로그 입력 핀은 A0 하나뿐
// ============================================================

// ================================================================
// 패턴 B (비활성)
// 용도: TMP36 아날로그 온도 센서 — A0 읽어 온도 계산 출력 (1초 주기)
//       배선: TMP36 OUT → A0, VCC=3.3V, GND
// ================================================================
// ================================================================
// [패턴 B 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "TMP36 아날로그 온도 센서 값을 읽어 출력하라"
//   2. "analogRead(A0) 를 이용해 온도를 계산하라"
// 활성화 방법:
//   1. 위 패턴 A setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// [수정 예시] 가변저항으로 대체: tempC 계산 제거, raw 값만 사용 (패턴 C)
// [주의] ESP8266 A0 입력 범위: 0~1.0V. 3.3V 직접 연결 시 분압 필요
//        NodeMCU 보드에 분압 회로 내장 → 보드에 따라 3.3V 직접 연결 가능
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
