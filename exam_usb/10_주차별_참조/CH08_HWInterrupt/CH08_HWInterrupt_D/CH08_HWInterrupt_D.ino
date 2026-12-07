// ============================================================
// CH08 / 패턴 D — 누르고 있는 동안 RGB 순환, 떼면 끄기
// [키워드] CHANGE, Timer1, 누르는 동안
// [동작] 터치 ISR → 타이머 ISR → loop 색 변경
// [배선] 터치 D4, RGB D1/D2/D3(저항), 공통 GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: rLedPin, gLedPin, bLedPin, touchPin, timerTickCount, ledState, stateChanged, isTouched
// FUNCTION: setRGB, detectsMovement, onTimerISR
// SETUP: Serial.begin(115200); pinMode(touchPin, INPUT); pinMode(rLedPin, OUTPUT); pinMode(gLedPin, OUTPUT); pinMode(bLedPin, OUTPUT); setRGB(false, false, false); attachInterrupt(...); timer1_isr_init(); timer1_attachInterrupt(onTimerISR); timer1_disable()
// LOOP: 터치 ISR → 타이머 ISR → loop 색 변경 (해당 조건문과 처리 부분 복사).
// [수정] timer1_write와 tick 횟수 변경. ISR 내 LCD/LoRa 금지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
const int rLedPin  = 5;   // D1 (GPIO5) — R
const int gLedPin  = 4;   // D2 (GPIO4) — G
const int bLedPin  = 0;   // D3 (GPIO0) — B
const int touchPin = 2;   // D4 (GPIO2) — 터치스위치

volatile int  timerTickCount = 0;
volatile int  ledState       = 0;  // 0=꺼짐 1=R 2=G 3=B 4=꺼짐→순환
volatile bool stateChanged   = false;
volatile bool isTouched      = false;


// ===== [3. FUNCTION] =====
void setRGB(bool r, bool g, bool b) {
  // 캐소드 공통: HIGH=켜짐
  digitalWrite(rLedPin, r ? HIGH : LOW);
  digitalWrite(gLedPin, g ? HIGH : LOW);
  digitalWrite(bLedPin, b ? HIGH : LOW);
}

// CHANGE 인터럽트 ISR — 눌림(LOW) / 뗌(HIGH) 구분
ICACHE_RAM_ATTR void detectsMovement() {
  int sensorVal = digitalRead(touchPin);
  if (sensorVal == LOW) {          // 눌림
    isTouched      = true;
    timerTickCount = 0;
    ledState       = 1;            // 첫 색: 빨강
    stateChanged   = true;
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
    timer1_write(1000000);         // 0.2초 주기
  } else {                         // 뗌
    isTouched    = false;
    timer1_disable();
    ledState     = 0;              // 즉시 꺼짐
    stateChanged = true;
  }
}

// Timer1 ISR — 0.2초마다 호출, 5회마다 색 변경
ICACHE_RAM_ATTR void onTimerISR() {
  if (!isTouched) return;
  timerTickCount++;
  if (timerTickCount >= 5) {       // 0.2 × 5 = 1초 경과
    timerTickCount = 0;
    ledState++;
    if (ledState > 4) ledState = 1;  // 1→2→3→4→1 순환
    stateChanged = true;
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  setRGB(false, false, false);

  attachInterrupt(digitalPinToInterrupt(touchPin), detectsMovement, CHANGE);

  timer1_isr_init();
  timer1_attachInterrupt(onTimerISR);
  timer1_disable();  // 초기: 타이머 꺼둠 (눌릴 때 활성화)

  Serial.println("터치 CHANGE + Timer1 RGB 순환 준비");
}


// ===== [5. LOOP] =====
void loop() {
  if (stateChanged) {
    stateChanged = false;
    switch (ledState) {
      case 1: setRGB(true,  false, false); Serial.println("RED");   break;
      case 2: setRGB(false, true,  false); Serial.println("GREEN"); break;
      case 3: setRGB(false, false, true);  Serial.println("BLUE");  break;
      case 4:
      case 0:
      default: setRGB(false, false, false); Serial.println("꺼짐"); break;
    }
  }
}
