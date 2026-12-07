// ================================================================
// 코드명   : CH09_Timer_A
// 용도     : Ticker 2초 주기 외부 LED 반전 (attach 사용)
// 원본     : CH09_Timer.ino 패턴 A
// 수정할곳 : ledPin(14), ticker.attach(2.0) 주기
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: Ticker 소프트웨어 타이머]
// 시험 키워드: "Ticker", "attach", "주기", "콜백"
//
// [1. INCLUDE]  #include <Ticker.h>
// [2. GLOBAL]   #define ledPin 14  // D5 — [수정] 다른 핀 가능
//               Ticker blinker;
// [3. FUNCTION] void changeState() { digitalWrite(ledPin, !digitalRead(ledPin)); }
// [4. SETUP]    blinker.attach(2.0, changeState);  // [수정] 주기(초)
// [5. LOOP]     비워둠 (Ticker가 백그라운드 처리)
//
// [수정 조건] 주기 1초: blinker.attach(1.0, changeState)
//             ms 단위: blinker.attach_ms(500, changeState)
//             1회만: blinker.once(5.0, changeState)
// [결합] LCD 카운터: changeState() 에서 tickFlag=true; → loop에서 처리
// [주의] Timer1과 analogWrite(PWM) 충돌 — 서보·PWM과 동시 사용 주의
// ============================================================

#include <Ticker.h>

// ===== [시험 수정 구간] =====
#define ledPin 14  // D5 (GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====

Ticker blinker;

void changeState() {
  digitalWrite(ledPin, !digitalRead(ledPin));
  Serial.println(digitalRead(ledPin) ? "LED ON" : "LED OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  blinker.attach(2.0, changeState);  // 2초마다 changeState 호출
  Serial.println("Ticker 2초 블링크 시작");
}

void loop() {
  // Ticker가 백그라운드에서 처리 → loop 비워도 됨
}
