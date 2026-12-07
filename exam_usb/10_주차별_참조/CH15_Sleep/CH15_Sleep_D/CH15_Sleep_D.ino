// ============================================================
// CH15 / 패턴 D — RTC에 카운트를 남겨 재부팅 후 유지
// [키워드] Deep Sleep, RTC 메모리, 센서
// [동작] RTC 읽기 → 측정/카운트 → RTC 쓰기 → sleep
// [배선] DHT22 DATA D7; D0→RST, 공통 GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: "DHT.h"
// GLOBAL: DHTPin, ledPin, SLEEP_US, dht
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); dht.begin(); pinMode(ledPin, OUTPUT); dht.readHumidity(); dht.readTemperature(); digitalWrite(ledPin, LOW); digitalWrite(ledPin, HIGH); Serial.flush(); ESP.deepSleep(SLEEP_US)
// LOOP: RTC 읽기 → 측정/카운트 → RTC 쓰기 → sleep (해당 조건문과 처리 부분 복사).
// [수정] RTC 구조/시간 변경 시 크기 정렬 확인.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "DHT.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define DHTPin  13     // D7
#define ledPin  14     // D5
#define SLEEP_US 40000000UL  // 40초
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHT22);


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 웨이크업 (타이머 40초 or 터치) ---");

  dht.begin();
  pinMode(ledPin, OUTPUT);

  // 측정
  delay(2000);
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 읽기 실패");
    digitalWrite(ledPin, LOW);
  } else {
    Serial.print("온도: "); Serial.print(t, 1); Serial.print(" °C  ");
    Serial.print("습도: "); Serial.print(h, 1); Serial.println(" %");
    // LED 점멸로 측정 완료 표시
    for (int i = 0; i < 3; i++) {
      digitalWrite(ledPin, HIGH); delay(100);
      digitalWrite(ledPin, LOW);  delay(100);
    }
  }

  // ===== [시험 수정 구간: 추가 작업 (전송 등)] =====
  // 여기에 LoRa 전송 등 추가 가능
  // ===== [수정 구간 끝] =====

  Serial.println("→ deepSleep 40초. D0↔RST + 터치스위치→RST 연결 필요.");
  Serial.flush();
  ESP.deepSleep(SLEEP_US);
}


// ===== [5. LOOP] =====
void loop() {}
