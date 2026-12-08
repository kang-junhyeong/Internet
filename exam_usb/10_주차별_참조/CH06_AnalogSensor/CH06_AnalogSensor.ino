// ============================================================
// [코드명] CH06_AnalogSensor
// [패턴] 통합 참조본 — DHT22 온습도 센서 (패턴 A 활성)
// [키워드] DHT22, TMP36, 가변저항, BH1750, analogRead, I2C
// [동작] 2초마다 DHT22 온습도 측정 및 출력
// [물리적 배선] DHT22 DATA D4
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: DHT22 온습도  → CH06_AnalogSensor_A/CH06_AnalogSensor_A.ino
//   B: TMP36 온도    → CH06_AnalogSensor_B/CH06_AnalogSensor_B.ino
//   C: 가변저항 ADC  → CH06_AnalogSensor_C/CH06_AnalogSensor_C.ino
//   D: BH1750 조도   → CH06_AnalogSensor_D/CH06_AnalogSensor_D.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// ============================================================

// ===== [1. INCLUDE] =====
#include "DHT.h"

// ===== [2. GLOBAL] =====
const int DHTPin = 2;     // D4(GPIO2) — 표준 배선. 교재 기준 D7(13)에서 변경
#define DHTType DHT22

DHT dht(DHTPin, DHTType);

unsigned long prevMillis = 0;
const long    interval   = 2000; // 2초 (DHT22 최소 샘플링 주기)

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(DHTPin, INPUT);
  dht.begin();
  Serial.println("DHT22 온습도 센서 시작");
}

// ===== [5. LOOP] =====
void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();    // 습도 (%)
    float t = dht.readTemperature(); // 온도 (°C)

    // isnan(): 센서 읽기 실패 시 NaN 반환 → 반드시 체크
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
