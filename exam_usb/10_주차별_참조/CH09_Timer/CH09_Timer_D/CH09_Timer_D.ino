// ============================================================
// CH09 / 패턴 D — 터치로 시작/정지하고 0.1초마다 시간 표시
// [키워드] 스톱워치, Ticker, 터치
// [동작] 터치 에지 → 시작/정지 → tickFlag → 출력
// [배선] 터치 OUT D4, VCC/GND
// [물리적 배선 — 터치센서 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC → 3.3V
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: touchPin, ticker100ms, running, tickFlag, startTime, elapsedMs, lastTouchState, currentTouchState
// FUNCTION: onTick
// SETUP: Serial.begin(115200); pinMode(touchPin, INPUT); ticker100ms.attach_ms(100, onTick)
// LOOP: 터치 에지 → 시작/정지 → tickFlag → 출력 (해당 조건문과 처리 부분 복사).
// [수정] attach_ms 주기와 표시 정밀도 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>


// ===== [2. GLOBAL] =====
#define touchPin 2  // D4 — 터치스위치 (LOW=터치됨)

Ticker ticker100ms;

volatile bool   running        = false;
volatile bool   tickFlag        = false;  // 0.1초마다 Ticker가 세트
unsigned long   startTime       = 0;
unsigned long   elapsedMs       = 0;

boolean lastTouchState    = HIGH;
boolean currentTouchState = HIGH;


// ===== [3. FUNCTION] =====
void onTick() {
  tickFlag = true;  // Ticker 콜백: 플래그만 세트
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  ticker100ms.attach_ms(100, onTick);  // 100ms마다 onTick 호출
  Serial.println("스톱워치: 터치=시작/정지");
}


// ===== [5. LOOP] =====
void loop() {
  // 터치 하강 에지 → start/stop 토글
  currentTouchState = digitalRead(touchPin);
  if (lastTouchState == HIGH && currentTouchState == LOW) {
    delay(20);  // 디바운스
    if (!running) {
      startTime = millis();
      running = true;
      Serial.println("▶ 스톱워치 시작");
    } else {
      elapsedMs = millis() - startTime;
      running = false;
      Serial.println("■ 정지: " + String(elapsedMs / 1000.0, 2) + "초");
    }
  }
  lastTouchState = currentTouchState;

  // 0.1초마다 경과 시간 출력 (running 중에만)
  if (tickFlag) {
    tickFlag = false;
    if (running) {
      unsigned long now = millis() - startTime;
      Serial.println("경과: " + String(now / 1000.0, 2) + "초");
    }
  }
}
