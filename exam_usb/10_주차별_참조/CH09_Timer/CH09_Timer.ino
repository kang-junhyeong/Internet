// ============================================================
// CH09_Timer — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: Ticker, 2초, LED 반전 → CH09_Timer_A/CH09_Timer_A.ino
// B: Ticker, RGB 순환 → CH09_Timer_B/CH09_Timer_B.ino
// C: PIR, Timer1, 10초 → CH09_Timer_C/CH09_Timer_C.ino
// D: 스톱워치, Ticker, 터치 → CH09_Timer_D/CH09_Timer_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [타이머 핵심 정리]
//
// [Ticker 소프트웨어 타이머]
//   #include <Ticker.h>  — ESP8266 코어 내장, 별도 설치 불필요
//   Ticker 객체명;
//   객체명.attach(초, 콜백);           // 초 단위 주기 반복
//   객체명.attach_ms(ms, 콜백);        // ms 단위 주기 반복
//   객체명.once(초, 콜백);             // 1회만 호출
//   객체명.detach();                   // 타이머 중지
//   콜백 안에서 긴 작업 금지 → 플래그 패턴 (CH09_D 패턴) 권장
//
// [Timer1 하드웨어 타이머]
//   timer1_isr_init();
//   timer1_attachInterrupt(ISR함수);
//   timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
//   timer1_write(5000000);  // 1초 (TIM_DIV16 기준: 5MHz → 1틱=0.2μs)
//   timer1_disable();
//   [계산] TIM_DIV16 → 80MHz÷16=5MHz / timer1_write(N) → N×0.2μs
//          1초   = 5,000,000 / 0.5초 = 2,500,000 / 0.2초 = 1,000,000
//   [주의] Timer1과 analogWrite(PWM) 충돌 — 함께 사용 불가
//          ISR 안에서 Serial·delay 금지 → 플래그/카운터만 조작
//
// [플래그 패턴 (Ticker/Timer1 → loop)]
//   volatile bool tickFlag = false;
//   콜백/ISR: tickFlag = true;   // 짧게 플래그만 세트
//   loop():   if (tickFlag) { tickFlag = false; /* 처리 */ }
// ============================================================

#include <Ticker.h>

// ================================================================
// 패턴 A (메인, compilable)
// 용도: Ticker 2초 주기 LED 반전 (attach 사용)
// 부품: 외부 LED D5(GPIO14)
// ================================================================

// [수정] LED 핀
#define ledPin 14  // D5(GPIO14) — 외부 LED

Ticker blinker;

void changeState() {
  digitalWrite(ledPin, !digitalRead(ledPin));
  Serial.println(digitalRead(ledPin) ? "LED ON" : "LED OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  // [수정] attach 첫 번째 인자: 주기(초)
  blinker.attach(2.0, changeState);  // 2초마다 changeState 호출
  Serial.println("Ticker 2초 블링크 시작");
}

void loop() {
  // Ticker가 백그라운드에서 처리 → loop 비워도 됨
}


// ================================================================
// 패턴 B (비활성)
// 용도: Ticker 1초마다 RGB 순환 (끄기→빨강→초록→파랑→끄기)
// 부품: RGB R=D7(GPIO13) G=D8(GPIO15) B=D0(GPIO16)
// ================================================================
/*
#include <Ticker.h>

#define rLedPin 13  // D7
#define gLedPin 15  // D8
#define bLedPin 16  // D0

Ticker rgbTicker;
int colorStep = 0;  // 0=끄기 1=빨강 2=초록 3=파랑

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 1: digitalWrite(rLedPin,HIGH); digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 2: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,HIGH); digitalWrite(bLedPin,LOW);  break;
    case 3: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,HIGH); break;
    default: break;
  }
}

void nextColor() {
  colorStep++;
  if (colorStep == 4) colorStep = 0;
  RGBLED_Display(colorStep);
  Serial.println("색상 단계: " + String(colorStep));
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  rgbTicker.attach(1.0, nextColor);  // 1초마다 nextColor 호출
  Serial.println("Ticker RGB 순환 시작");
}

void loop() {
  // Ticker가 백그라운드에서 처리
}
*/


// ================================================================
// 패턴 C (비활성)
// 용도: Timer1 하드웨어 타이머 — PIR 감지 → 1초 카운트 × 10초
//       PIR 감지 시 타이머 시작 → 1초마다 count++ → 10초 되면 멈춤
// 부품: PIR D4(GPIO2), 외부 LED D5(GPIO14)
// [계산] timer1_write(5000000) → 5MHz × 1틱=0.2μs → 1초
// ================================================================
/*
#define pirPin  2   // D4 — PIR (RISING 인터럽트)
#define ledPin 14   // D5 — 외부 LED

volatile int count       = 0;
const    int timeSeconds = 10;  // 카운트할 총 초

void IRAM_ATTR detectsMovement(void);
void IRAM_ATTR printCounter(void);

void IRAM_ATTR detectsMovement(void) {
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  timer1_write(5000000);  // 1초 = 5,000,000 틱 (DIV16, 5MHz)
  count = 0;
}

void IRAM_ATTR printCounter(void) {
  count++;
  if (count == timeSeconds) {
    timer1_disable();  // 10초 되면 타이머 중지
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  timer1_isr_init();
  timer1_attachInterrupt(printCounter);
  attachInterrupt(digitalPinToInterrupt(pirPin), detectsMovement, RISING);
  Serial.println("PIR+Timer1 준비. 움직임 감지 대기...");
}

void loop() {
  static int lastCount = -1;
  if (count != lastCount) {
    lastCount = count;
    if (count == 0) {
      digitalWrite(ledPin, HIGH);
      Serial.println("움직임 감지! 카운트 시작");
    }
    Serial.println("count = " + String(count) + " 초");
    if (count == timeSeconds) {
      digitalWrite(ledPin, LOW);
      Serial.println("카운트 완료 → LED OFF");
    }
  }
}
*/


// ================================================================
// 패턴 D (비활성)
// 용도: Ticker + millis() 조합 스톱워치
//       터치버튼 D4(GPIO2) — 한번 누르면 start, 다시 누르면 stop
//       0.1초마다 Ticker가 경과 시간 갱신 → loop에서 출력
// ================================================================
/*
#include <Ticker.h>

#define touchPin 2  // D4 — 터치스위치 (LOW=터치됨)

Ticker ticker100ms;

volatile bool   running        = false;
volatile bool   tickFlag        = false;  // 0.1초마다 Ticker가 세트
unsigned long   startTime       = 0;
unsigned long   elapsedMs       = 0;

boolean lastTouchState    = HIGH;
boolean currentTouchState = HIGH;

void onTick() {
  tickFlag = true;  // Ticker 콜백: 플래그만 세트
}

void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  ticker100ms.attach_ms(100, onTick);  // 100ms마다 onTick 호출
  Serial.println("스톱워치: 터치=시작/정지");
}

void loop() {
  currentTouchState = digitalRead(touchPin);
  if (lastTouchState == HIGH && currentTouchState == LOW) {
    delay(20);  // 디바운스
    if (!running) {
      startTime = millis();
      running = true;
      Serial.println("스톱워치 시작");
    } else {
      elapsedMs = millis() - startTime;
      running = false;
      Serial.println("정지: " + String(elapsedMs / 1000.0, 2) + "초");
    }
  }
  lastTouchState = currentTouchState;

  if (tickFlag) {
    tickFlag = false;
    if (running) {
      unsigned long now = millis() - startTime;
      Serial.println("경과: " + String(now / 1000.0, 2) + "초");
    }
  }
}
*/
