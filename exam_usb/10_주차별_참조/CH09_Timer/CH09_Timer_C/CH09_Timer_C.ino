// ============================================================
// CH09 / 패턴 C — 움직임 감지 후 1초마다 카운트
// [키워드] PIR, Timer1, 10초
// [동작] PIR ISR → timer1 시작 → 카운트 ISR → loop 출력
// [배선] PIR OUT D4, LED D5-저항-GND
// [물리적 배선 — PIR 모션 센서]
// 모듈 기판 핀 레이블 기준:
//   VCC → 5V (또는 3.3V, 모듈 스펙 확인)
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 감지=HIGH, 미감지=LOW
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: pirPin, ledPin, count, timeSeconds
// FUNCTION: detectsMovement, printCounter
// SETUP: Serial.begin(115200); pinMode(pirPin, INPUT); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); timer1_attachInterrupt(printCounter); attachInterrupt(digitalPinToInterrupt(pirPin), detectsMovement, RISING)
// LOOP: PIR ISR → timer1 시작 → 카운트 ISR → loop 출력 (해당 조건문과 처리 부분 복사).
// [수정] 총 초/틱 수정. 원본은 부팅 시 count=0 처리 주의.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // D4 — PIR (RISING 인터럽트)
#define ledPin 14   // D5 — 외부 LED

volatile int count       = 0;
const    int timeSeconds = 10;  // 카운트할 총 초

// 전방선언 (IRAM_ATTR ISR은 반드시 전방선언)
void IRAM_ATTR detectsMovement(void);
void IRAM_ATTR printCounter(void);


// ===== [3. FUNCTION] =====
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


// ===== [4. SETUP] =====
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


// ===== [5. LOOP] =====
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
