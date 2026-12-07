// ==============================================================
// [CH09 기능 구성표]
// ┌──────────┬──────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                             │ 분리파일     │
// ├──────────┼──────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ Ticker 2초 주기 LED 반전 (attach)                │ _A/          │
// │ 패턴 B   │ Ticker 1초 RGB 순환 (attach)                     │ 없음         │
// │ 패턴 C   │ Timer1 하드웨어 타이머 — PIR 감지 → 10초 카운트  │ 없음         │
// │ 패턴 D   │ Ticker + millis 스톱워치 (attach_ms 100ms)        │ 없음         │
// └──────────┴──────────────────────────────────────────────────┴──────────────┘
// 시험 전략: Ticker 주기 블링크 → 패턴 A
//            Ticker RGB 순환 → 패턴 B  / Timer1 정밀 카운트 → 패턴 C
// ==============================================================

// CH09_Timer.ino — Ticker / Timer1 타이머 패턴 참조 (9장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
//
// ─ Ticker 라이브러리 (소프트웨어 타이머)
//     ESP8266 코어 내장 → 별도 설치 불필요
//     #include <Ticker.h>
//     Ticker 객체명;
//     객체명.attach(초, 콜백함수);        // 초 단위 주기 반복
//     객체명.attach_ms(ms, 콜백함수);     // ms 단위 주기 반복
//     객체명.once(초, 콜백함수);          // 1회만 실행
//     객체명.detach();                    // 중지
//     콜백은 소프트웨어 타이머에서 호출 → IRAM_ATTR 없어도 동작
//     ※ 콜백 안에서 delay(), Wire, Serial 사용 가능하나 짧게 유지 권장
//
// ─ Timer1 하드웨어 타이머 (정밀 주기 인터럽트)
//     #include 불필요 (ESP8266 코어 내장)
//     timer1_attachInterrupt(ISR함수);
//     timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);  // 반복모드
//     timer1_enable(TIM_DIV16, TIM_EDGE, TIM_SINGLE); // 1회모드
//     timer1_write(틱수);    // 타이머 시작, 틱수 후 ISR 호출
//     timer1_disable();      // 타이머 중지
//
//     틱 계산 (DIV16, 80MHz/16=5MHz):
//       1초 = 5,000,000 틱
//       0.5초 = 2,500,000 틱
//       최대 약 1.68초 (8,388,607 틱)
//     ※ ISR에 반드시 IRAM_ATTR 붙일 것
//     ※ TIM_DIV1(80MHz): 1틱=12.5ns
//        TIM_DIV16(5MHz): 1틱=200ns  ← 주로 사용
//        TIM_DIV256(312.5kHz): 1틱=3.2us
//
// ─ volatile 변수
//     ISR과 loop()가 공유하는 변수는 반드시 volatile 선언
//     예: volatile int count = 0;
//         volatile bool flag = false;
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// ─ RGB LED (캐소드 공통, 220Ω 직렬):
//     R=D1(GPIO5)  G=D2(GPIO4)  B=D3(GPIO0)
// =====================================================================

#include <Ticker.h>

// ============================================================
// [기능 조립 가이드: Ticker 소프트웨어 타이머]
// 시험 키워드: "Ticker", "attach", "주기", "플래그", "콜백"
//
// [1. INCLUDE]  #include <Ticker.h>  — ESP8266 코어 내장, 별도 설치 불필요
// [2. GLOBAL]   Ticker 객체명;
//               volatile bool tickFlag = false;  // 플래그 패턴 시
// [3. FUNCTION] void onTick() { tickFlag = true; }
//               // [주의] 콜백 안에서 Serial·Wire·lcd 직접 호출 가능하나 짧게 유지 권장
// [4. SETUP]    객체명.attach(초, 콜백);           // 초 단위 주기 반복
//               객체명.attach_ms(ms, 콜백);        // ms 단위 주기 반복
//               객체명.once(초, 콜백);             // 1회만
//               객체명.detach();                   // 중지
// [5. LOOP]     if (tickFlag) { tickFlag=false; /* 처리 */ }
//
// [수정 조건] 주기 변경: attach(2.0, ...) → attach(0.5, ...)
//             ms 단위: attach_ms(100, onTick) → 100ms마다 호출
// [추가 예시] Timer1 1초:
//   timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
//   timer1_write(5000000);  // 5MHz × 1틱=0.2µs → 5000000틱=1초
// [주의] Timer1과 analogWrite(PWM) 충돌 — 같이 쓰면 PWM 비활성화됨
//        ISR 내부 플래그만 세트, 실제 처리는 loop()에서
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: Ticker 2초 주기 LED 반전 (attach 사용)
// 부품: 외부 LED D5(GPIO14)
// 시리얼: 115200
// ================================================================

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


// ================================================================
// 패턴 B (비활성)
// 용도: Ticker 1초마다 RGB 순환 (끄기→빨강→초록→파랑→끄기)
// 부품: RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0)
// ================================================================
/*
#include <Ticker.h>

#define rLedPin 5  // D1
#define gLedPin 4  // D2
#define bLedPin 0  // D3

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
//
// 주의: PIR ISR에서 timer1_enable + timer1_write 호출
//       printCounter ISR에서 count 증가 + 종료 조건 체크
// ================================================================
/*
#define pirPin  2   // D4 — PIR (RISING 인터럽트)
#define ledPin 14   // D5 — 외부 LED

volatile int count       = 0;
const    int timeSeconds = 10;  // 카운트할 총 초

// 전방선언 (IRAM_ATTR ISR은 반드시 전방선언)
void IRAM_ATTR detectsMovement(void);
void IRAM_ATTR printCounter(void);

void IRAM_ATTR detectsMovement(void) {
  // PIR 감지: 타이머 시작, 카운트 초기화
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

  // Timer1 ISR 등록 (아직 enable은 안함)
  timer1_attachInterrupt(printCounter);

  // PIR 인터럽트 등록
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
*/
