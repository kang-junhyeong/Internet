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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 2초마다 자동 반전)
// 결과: D5 LED 2초마다 ON/OFF, 시리얼에 "LED ON/OFF" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: ledPin, blinker
// FUNCTION: changeState
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); blinker.attach(2.0, changeState)
// LOOP: 비어있음 (Ticker가 백그라운드에서 처리)
// [수정] attach 초 단위 수정. 복합 기능은 콜백에 플래그만 두고 loop에서 처리.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define ledPin
// 주기 변경          → blinker.attach(2.0, changeState) 의 2.0 수정 (초 단위)
// ms 단위 주기       → blinker.attach_ms(2000, changeState) 로 변경
// [주의] Ticker 콜백 내에서 delay() 금지
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>

// ===== [시험 수정 구간] =====
// ===== [2. GLOBAL] =====
#define ledPin 14  // [수정] D5(GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====

Ticker blinker;


// ===== [3. FUNCTION] =====
// [역할] Ticker 콜백 — LED 반전
// [주의] 콜백 내에서 delay() 금지
void changeState() {
  digitalWrite(ledPin, !digitalRead(ledPin));
  Serial.println(digitalRead(ledPin) ? "LED ON" : "LED OFF");
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  // [수정] attach(초, 함수명) 또는 attach_ms(밀리초, 함수명)
  blinker.attach(2.0, changeState);  // [수정] 2초마다 changeState 호출
  Serial.println("Ticker 2초 블링크 시작");
}


// ===== [5. LOOP] =====
void loop() {
  // [공통] Ticker가 백그라운드에서 처리 → loop 비워도 됨
}
