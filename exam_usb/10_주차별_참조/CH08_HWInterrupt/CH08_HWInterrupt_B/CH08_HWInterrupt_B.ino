// ============================================================
// CH08 / 패턴 B — 감지하면 LED 2초 ON
// [키워드] PIR, RISING, 인터럽트
// [동작] ISR 플래그 → loop LED 켜기 → 끄기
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
// GLOBAL: pirPin, ledPin, motionFlag
// FUNCTION: detectMotion
// SETUP: Serial.begin(115200); pinMode(pirPin, INPUT); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); attachInterrupt(digitalPinToInterrupt(pirPin), detectMotion, RISING)
// LOOP: ISR 플래그 → loop LED 켜기 → 끄기 (해당 조건문과 처리 부분 복사).
// [수정] delay와 에지 변경. ISR 내 출력/통신 금지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // D4 — PIR (HIGH=감지)
#define ledPin 14   // D5 — 외부 LED

volatile bool motionFlag = false;

void IRAM_ATTR detectMotion(void);


// ===== [3. FUNCTION] =====
void IRAM_ATTR detectMotion(void) {
  motionFlag = true;  // 플래그만 세트 → loop에서 처리
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  attachInterrupt(digitalPinToInterrupt(pirPin), detectMotion, RISING);
  Serial.println("PIR 인터럽트 준비. 움직임 대기...");
}


// ===== [5. LOOP] =====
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
