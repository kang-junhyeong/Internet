// ==============================================================
// [CH08 기능 구성표]
// ┌──────────┬────────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                               │ 분리파일     │
// ├──────────┼────────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 터치 FALLING 인터럽트 → RGB 순환 (IRAM_ATTR)      │ _A/          │
// │ 패턴 B   │ PIR RISING 인터럽트 → 플래그 → LED ON (안전방식) │ 없음         │
// │ 패턴 C   │ 인터럽트 + millis 디바운스 (200ms 무시)            │ 없음         │
// │ 패턴 D   │ 터치 CHANGE + Timer1 → 누르는 동안 RGB 순환       │ 없음         │
// └──────────┴────────────────────────────────────────────────────┴──────────────┘
// 시험 전략: 터치 인터럽트 RGB → 패턴 A  / 플래그 방식 → 패턴 B
//            디바운스 필요 → 패턴 C  / CHANGE+Timer1 → 패턴 D
// ==============================================================

// CH08_HWInterrupt.ino — 하드웨어 인터럽트 패턴 참조 (8장)
// 패턴 A~C: 코드 검토 완료 / 실제 하드웨어 검증 필요
// 패턴 D [추가]: 10주차 과제 기반 — CHANGE 에지 + Timer1 조합 / 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
//
// ─ attachInterrupt(digitalPinToInterrupt(pin), ISR, mode)
//     mode: RISING (LOW→HIGH), FALLING (HIGH→LOW), CHANGE (변화 시)
//     예: attachInterrupt(digitalPinToInterrupt(2), myISR, FALLING);
//
// ─ detachInterrupt(digitalPinToInterrupt(pin))  // 인터럽트 해제
//
// ─ ISR 작성 규칙:
//     1. 함수 앞에 반드시 IRAM_ATTR 붙이기
//        → ISR은 IRAM(내부 RAM)에 적재해야 Flash 접근 중에도 호출 가능
//     2. 공유 변수는 volatile 선언
//        → 컴파일러 최적화로 변수가 캐시되는 것을 방지
//     3. ISR 안에서 delay(), Wire, Serial.print() 사용 금지
//        (원본 강의 코드에는 Serial 있으나 실제로는 불안정 → 플래그 방식 권장)
//     4. ISR은 최대한 짧게 (플래그만 세트하고 loop에서 처리)
//
// ─ 전방선언 필수:
//     IRAM_ATTR 붙은 ISR은 attachInterrupt보다 앞에 선언해야 함
//     예: void IRAM_ATTR myISR(void);  // ← 함수 정의 전에 이 줄 추가
//
// ─ 인터럽트 가능 핀:
//     D1~D8 모두 가능
//     D0 (GPIO16): 인터럽트 불가
//     D3 (GPIO0), D4 (GPIO2): 부팅 스트래핑 핀 — 사용 주의
//
// ─ 터치스위치: 평상시 HIGH, 터치=LOW → FALLING 인터럽트
// ─ PIR: 평상시 LOW, 감지=HIGH → RISING 인터럽트
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// ─ RGB LED (캐소드 공통, 220Ω 직렬):
//     R=D1(GPIO5)  G=D2(GPIO4)  B=D3(GPIO0)
// =====================================================================

// ============================================================
// [기능 조립 가이드: 하드웨어 인터럽트]
// 시험 키워드: "IRAM_ATTR", "attachInterrupt", "FALLING", "volatile", "전방선언"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   volatile int touchInputNum = 0;  // [필수] volatile
//               void IRAM_ATTR touchOccur(void);  // [필수] 전방선언
// [3. FUNCTION] void IRAM_ATTR touchOccur(void) { touchInputNum++; ... }
//               // [주의] ISR 안에서 Serial·delay·Wire 절대 금지
// [4. SETUP]    attachInterrupt(digitalPinToInterrupt(pin), touchOccur, FALLING);
// [5. LOOP]     static int lastNum = -1;
//               if (touchInputNum != lastNum) { lastNum=touchInputNum; RGBLED_Display(...); }
//
// [수정 조건] 모드 변경: FALLING → RISING (PIR), CHANGE (눌림+뗌 모두)
// [추가 예시] Polling → 인터럽트 전환:
//   기존 loop()의 digitalRead 조건문 제거
//   대신 attachInterrupt 추가, ISR에서 플래그 세트, loop에서 처리
// [주의] ISR 앞에 반드시 전방선언: void IRAM_ATTR 함수명(void);
//        공유 변수 반드시 volatile / D0(GPIO16) 인터럽트 불가
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 터치스위치 FALLING 인터럽트 → RGB LED 순환
//       끄기→빨강→초록→파랑→끄기 (touchInputNum 0→1→2→3→0)
//       IRAM_ATTR ISR, volatile 변수, 전방선언 포함
// 부품: 터치스위치 D4(GPIO2), RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0)
// 시리얼: 115200
// ================================================================

// ===== [시험 수정 구간] =====
#define touchSensorPin 2  // D4 (GPIO2) — 터치스위치
#define rLedPin        5  // D1 (GPIO5) — R
#define gLedPin        4  // D2 (GPIO4) — G
#define bLedPin        0  // D3 (GPIO0) — B
// ===== [수정 구간 끝] =====

volatile int touchInputNum = 0;  // ISR과 loop 공유 → volatile 필수

// 전방선언: IRAM_ATTR ISR은 attachInterrupt 호출 전에 선언 필요
void IRAM_ATTR touchOccur(void);

void IRAM_ATTR touchOccur(void) {
  touchInputNum++;
  if (touchInputNum == 4) touchInputNum = 0;
  // ※ ISR 안에서 Serial.println 금지 → loop에서 출력
}

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);  // 초기: 모두 끄기

  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
  Serial.println("터치 인터럽트 RGB 순환 준비");
}

void loop() {
  static int lastNum = -1;
  if (touchInputNum != lastNum) {
    lastNum = touchInputNum;
    RGBLED_Display(touchInputNum);
  }
  delay(10);
}


// ================================================================
// 패턴 B (비활성)
// 용도: PIR RISING 인터럽트 → 플래그 세트 → loop에서 LED ON + 시리얼 출력
//       ISR 안 Serial 없는 안전한 방식 (플래그 패턴)
// 부품: PIR D4(GPIO2), 외부 LED D5(GPIO14)
// ================================================================
/*
#define pirPin  2   // D4 — PIR (HIGH=감지)
#define ledPin 14   // D5 — 외부 LED

volatile bool motionFlag = false;

void IRAM_ATTR detectMotion(void);

void IRAM_ATTR detectMotion(void) {
  motionFlag = true;  // 플래그만 세트 → loop에서 처리
}

void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  attachInterrupt(digitalPinToInterrupt(pirPin), detectMotion, RISING);
  Serial.println("PIR 인터럽트 준비. 움직임 대기...");
}

void loop() {
  if (motionFlag) {
    motionFlag = false;              // 플래그 클리어
    Serial.println("움직임 감지!");
    digitalWrite(ledPin, HIGH);
    delay(2000);                     // 2초 켜두기
    digitalWrite(ledPin, LOW);
    Serial.println("LED OFF");
  }
}
*/


// ================================================================
// 패턴 C (비활성)
// 용도: 인터럽트 + millis 기반 디바운스 (200ms 무시)
//       터치 FALLING 인터럽트 → 200ms 이내 재진입 무시
// 부품: 터치스위치 D4(GPIO2), 외부 LED D5(GPIO14)
// ================================================================
/*
#define touchPin 2   // D4 — 터치스위치
#define ledPin  14   // D5 — 외부 LED

volatile unsigned long lastIsr   = 0;
volatile int           touchCount = 0;

void IRAM_ATTR bounced(void);

void IRAM_ATTR bounced(void) {
  if (millis() - lastIsr > 200) {   // 200ms 경과했을 때만 카운트
    touchCount++;
    lastIsr = millis();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  attachInterrupt(digitalPinToInterrupt(touchPin), bounced, FALLING);
  Serial.println("디바운스 인터럽트 준비");
}

void loop() {
  static int lastCount = 0;
  if (touchCount != lastCount) {
    lastCount = touchCount;
    Serial.println("터치 횟수: " + String(touchCount));
    digitalWrite(ledPin, (touchCount % 2 == 1) ? HIGH : LOW);  // 홀수=ON, 짝수=OFF
  }
}
*/


// ================================================================
// 패턴 D (비활성) [10주차 과제 패턴]
// 용도: 터치 CHANGE 인터럽트 + Timer1 하드웨어 타이머
//       누르는 동안: 0.2초 × 5 = 1초마다 RGB 순환 (R→G→B→꺼짐)
//       떼면: 즉시 LED 꺼짐
// 부품: 터치스위치 D4(GPIO2), RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0)
// 시리얼: 115200
// 인터넷 의존: 없음
// ─ 핵심 차이 (패턴 A vs D):
//     패턴 A: FALLING만 → 뗄 때 반응 없음
//     패턴 D: CHANGE → 눌림/뗌 모두 감지, 타이머로 주기 순환
// ─ Timer1 계산:
//     TIM_DIV16 → 클럭 = 80MHz / 16 = 5MHz → 1틱 = 0.2μs
//     timer1_write(1000000) → 1,000,000 × 0.2μs = 0.2초
//     5틱 = 1초
// ================================================================
/*
const int rLedPin  = 5;   // D1 (GPIO5) — R
const int gLedPin  = 4;   // D2 (GPIO4) — G
const int bLedPin  = 0;   // D3 (GPIO0) — B
const int touchPin = 2;   // D4 (GPIO2) — 터치스위치

volatile int  timerTickCount = 0;
volatile int  ledState       = 0;  // 0=꺼짐 1=R 2=G 3=B 4=꺼짐→순환
volatile bool stateChanged   = false;
volatile bool isTouched      = false;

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
*/
