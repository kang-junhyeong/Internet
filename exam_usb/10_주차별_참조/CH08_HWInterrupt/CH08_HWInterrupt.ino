// ============================================================
// CH08_HWInterrupt — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: 터치, FALLING, 인터럽트, RGB → CH08_HWInterrupt_A/CH08_HWInterrupt_A.ino
// B: PIR, RISING, 인터럽트 → CH08_HWInterrupt_B/CH08_HWInterrupt_B.ino
// C: 디바운스, 카운트, 인터럽트 → CH08_HWInterrupt_C/CH08_HWInterrupt_C.ino
// D: CHANGE, Timer1, 누르는 동안 → CH08_HWInterrupt_D/CH08_HWInterrupt_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [인터럽트 핵심 규칙]
//   ISR 함수: IRAM_ATTR (또는 ICACHE_RAM_ATTR) 필수
//   공유 변수: volatile 필수
//   ISR 안: Serial, delay, Wire, lcd 절대 금지 → 플래그만 세트
//   등록: attachInterrupt(digitalPinToInterrupt(핀), ISR함수, 에지)
//   에지: FALLING(하강) / RISING(상승) / CHANGE(양쪽)
//
// [Timer1 계산]
//   TIM_DIV16 → 5MHz → 1틱=0.2μs
//   timer1_write(5000000) → 1초
//   timer1_write(1000000) → 0.2초
// ============================================================

#define touchSensorPin 2  // D4(GPIO2) — 터치스위치
#define rLedPin       13  // D7(GPIO13) — R
#define gLedPin       15  // D8(GPIO15) — G
#define bLedPin       16  // D0(GPIO16) — B

volatile int touchInputNum = 0;  // ISR과 loop 공유 → volatile 필수

// 전방선언: IRAM_ATTR ISR은 attachInterrupt 호출 전에 선언 필요
void IRAM_ATTR touchOccur(void);

void IRAM_ATTR touchOccur(void) {
  touchInputNum++;
  if (touchInputNum == 4) touchInputNum = 0;
  // ISR 안에서 Serial.println 금지 → loop에서 출력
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
// 부품: 터치스위치 D4(GPIO2), RGB R=D7(GPIO13) G=D8(GPIO15) B=D0(GPIO16)
// 시리얼: 115200
// 인터넷 의존: 없음
// Timer1 계산: TIM_DIV16 → 5MHz / timer1_write(1000000) → 0.2초 / 5틱=1초
// ================================================================
/*
const int rLedPin  = 13;  // D7(GPIO13) — R
const int gLedPin  = 15;  // D8(GPIO15) — G
const int bLedPin  = 16;  // D0(GPIO16) — B
const int touchPin = 2;   // D4(GPIO2) — 터치스위치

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
