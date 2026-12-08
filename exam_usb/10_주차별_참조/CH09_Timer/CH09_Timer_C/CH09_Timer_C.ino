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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: PIR 센서(D4) 앞에서 움직임 발생
// 결과: LED ON 후 1초마다 count 출력, 10초 후 LED OFF
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: pirPin, ledPin, count, timeSeconds
// FUNCTION: detectsMovement (IRAM_ATTR ISR), printCounter (IRAM_ATTR ISR)
// SETUP: Serial.begin; timer1_attachInterrupt; attachInterrupt(RISING)
// LOOP: count 변화 확인 → LED + 출력
// [수정] 총 초/틱 수정. 원본은 부팅 시 count=0 처리 주의.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define pirPin / ledPin
// 카운트 총 시간 변경 → timeSeconds 변수
// 타이머 주기 변경   → timer1_write(5000000) 수정 (1초=5000000, TIM_DIV16)
// [주의] Timer1 계산: TIM_DIV16 = 5MHz. 주기(초) × 5,000,000 = timer1_write 인자
// [주의] ISR 함수는 IRAM_ATTR 필수, delay/Serial 사용 금지
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // [수정] D4(GPIO2) — PIR (RISING 인터럽트)
#define ledPin 14   // [수정] D5(GPIO14) — 외부 LED

// [주의] ISR과 loop 공유 변수는 volatile 필수
volatile int count       = 0;
const    int timeSeconds = 10;  // [수정] 카운트할 총 초

// 전방선언 (IRAM_ATTR ISR은 반드시 전방선언)
void IRAM_ATTR detectsMovement(void);
void IRAM_ATTR printCounter(void);


// ===== [3. FUNCTION] =====
// [역할] PIR 상승에지 ISR — 타이머 시작 및 카운트 초기화
// [주의] ISR 안에서 Serial/delay 금지
void IRAM_ATTR detectsMovement(void) {
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  // [수정] 1초 = TIM_DIV16(5MHz) × 1s = 5,000,000. 2초=10000000, 0.5초=2500000
  timer1_write(5000000);
  count = 0;
}

// [역할] Timer1 ISR — 1초마다 카운트 증가, 완료 시 타이머 중지
// [주의] ISR 안에서 Serial/delay 금지
void IRAM_ATTR printCounter(void) {
  count++;
  if (count == timeSeconds) {
    timer1_disable();  // 목표 초 되면 타이머 중지
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 입력/출력 핀 초기화
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // Timer1 ISR 등록 (아직 enable은 안함)
  timer1_attachInterrupt(printCounter);

  // [수정] 에지 조건: RISING(상승=감지시작)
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
