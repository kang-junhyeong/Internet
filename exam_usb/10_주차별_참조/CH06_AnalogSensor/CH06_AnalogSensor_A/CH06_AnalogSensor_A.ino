// ================================================================
// 코드명   : CH06_AnalogSensor_A
// 용도     : DHT22 온습도 2초마다 읽어 시리얼 출력
// 원본     : CH06_AnalogSensor.ino 패턴 A
// 수정할곳 : DHTPin(13→12), interval(2000), DHTType(DHT22→DHT11)
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: DHT22 온습도 센서]
// 시험 키워드: "DHT22", "온도", "습도", "isnan", "readTemperature"
//
// [1. INCLUDE]  #include "DHT.h"
// [2. GLOBAL]   const int DHTPin = 13;  // D7 — [수정] D6=12
//               #define DHTType DHT22   // [수정] DHT11
//               DHT dht(DHTPin, DHTType);
//               unsigned long prevMillis = 0;
//               const long interval = 2000;
// [3. FUNCTION] 없음
// [4. SETUP]    pinMode(DHTPin, INPUT); dht.begin(); Serial.begin(115200);
// [5. LOOP]     millis() 비교 → readHumidity() / readTemperature()
//               isnan(h)||isnan(t) 체크 → 출력
//
// [수정 조건] 온도만: h 관련 코드 삭제
//             핀 D6: DHTPin = 12 (LoRa D5/D6 사용 시 D6 충돌 주의)
// [추가 예시] LoRa 엔드노드 DHT 송신:
//   loraSend(PEER_ADDRESS, String(t,1) + "/" + String(h,1));
// [추가 예시] LCD 출력: CH10 패턴 B와 결합 (interval 변수 공유)
// ============================================================

// ===== [시험 수정 구간] =====
#include "DHT.h"
const int DHTPin = 13;    // D7 (교재 기준) — [수정] D6=12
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
