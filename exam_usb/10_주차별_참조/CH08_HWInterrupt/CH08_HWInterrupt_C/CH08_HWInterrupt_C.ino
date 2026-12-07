// ============================================================
// CH08 / 패턴 C — 짧은 중복 터치를 무시하고 횟수 출력
// [키워드] 디바운스, 카운트, 인터럽트
// [동작] ISR 시간 확인 → 카운트 → loop 출력
// [배선] 터치 D4, LED D5-저항-GND
// [물리적 배선 — 터치센서 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC → 3.3V
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: touchPin, ledPin, lastIsr, touchCount
// FUNCTION: bounced
// SETUP: Serial.begin(115200); pinMode(touchPin, INPUT); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); attachInterrupt(digitalPinToInterrupt(touchPin), bounced, FALLING)
// LOOP: ISR 시간 확인 → 카운트 → loop 출력 (해당 조건문과 처리 부분 복사).
// [수정] 200ms 변경, 홀짝 LED 조건 수정.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define touchPin 2   // D4 — 터치스위치
#define ledPin  14   // D5 — 외부 LED

volatile unsigned long lastIsr   = 0;
volatile int           touchCount = 0;

void IRAM_ATTR bounced(void);


// ===== [3. FUNCTION] =====
void IRAM_ATTR bounced(void) {
  if (millis() - lastIsr > 200) {   // 200ms 경과했을 때만 카운트
    touchCount++;
    lastIsr = millis();
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  attachInterrupt(digitalPinToInterrupt(touchPin), bounced, FALLING);
  Serial.println("디바운스 인터럽트 준비");
}


// ===== [5. LOOP] =====
void loop() {
  static int lastCount = 0;
  if (touchCount != lastCount) {
    lastCount = touchCount;
    Serial.println("터치 횟수: " + String(touchCount));
    digitalWrite(ledPin, (touchCount % 2 == 1) ? HIGH : LOW);  // 홀수=ON, 짝수=OFF
  }
}
