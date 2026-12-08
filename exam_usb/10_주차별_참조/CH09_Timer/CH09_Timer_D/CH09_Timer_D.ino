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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 터치=시작, 다시 터치=정지
// 결과: 시작→0.1초마다 경과 출력, 정지→최종 시간 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: touchPin, ticker100ms, running, tickFlag, startTime, elapsedMs, lastTouchState, currentTouchState
// FUNCTION: onTick
// SETUP: Serial.begin(115200); pinMode(touchPin, INPUT); ticker100ms.attach_ms(100, onTick)
// LOOP: 터치 에지 → 시작/정지 → tickFlag → 출력
// [수정] attach_ms 주기와 표시 정밀도 변경.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define touchPin
// 출력 주기 변경     → ticker100ms.attach_ms(100, onTick) 의 100 수정 (ms 단위)
// 출력 정밀도 변경   → Serial.println(now / 1000.0, 2) 에서 소수점 자리 수 수정
// [주의] Ticker 콜백 내에서 delay() 금지
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>


// ===== [2. GLOBAL] =====
#define touchPin 2  // [수정] D4(GPIO2) — 터치스위치 (LOW=터치됨)

Ticker ticker100ms;

// [주의] Ticker 콜백과 loop 공유 변수는 volatile 권장
volatile bool   running        = false;
volatile bool   tickFlag        = false;  // [공통] 0.1초마다 Ticker가 세트
unsigned long   startTime       = 0;
unsigned long   elapsedMs       = 0;

boolean lastTouchState    = HIGH;
boolean currentTouchState = HIGH;


// ===== [3. FUNCTION] =====
// [역할] Ticker 콜백 — tickFlag만 세트 (실제 처리는 loop에서)
// [주의] 콜백 내에서 delay() 금지
void onTick() {
  tickFlag = true;
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  // [수정] attach_ms(밀리초, 함수명). 100ms마다 onTick 호출
  ticker100ms.attach_ms(100, onTick);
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
      // [예시] 1234ms → "1.23초"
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
