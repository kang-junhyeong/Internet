// ============================================================
// CH09 / 패턴 A — Ticker로 LED 주기 반전
// [키워드] Ticker, 2초, LED 반전
// [동작] setup attach → 콜백 → LED 반전
// [배선] LED D5-저항-GND
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: ledPin, blinker
// FUNCTION: changeState
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); blinker.attach(2.0, changeState)
// LOOP: setup attach → 콜백 → LED 반전 (해당 조건문과 처리 부분 복사).
// [수정] attach 초 단위 수정. 복합 기능은 콜백에 플래그만 두고 loop에서 처리.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define ledPin 14  // D5 (GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====

Ticker blinker;


// ===== [3. FUNCTION] =====
void changeState() {
  digitalWrite(ledPin, !digitalRead(ledPin));
  Serial.println(digitalRead(ledPin) ? "LED ON" : "LED OFF");
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  blinker.attach(2.0, changeState);  // 2초마다 changeState 호출
  Serial.println("Ticker 2초 블링크 시작");
}


// ===== [5. LOOP] =====
void loop() {
  // Ticker가 백그라운드에서 처리 → loop 비워도 됨
}
