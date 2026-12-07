// ============================================================
// CH07 / 패턴 C — ADC 값에 따라 LED 밝기 조절
// [키워드] PWM, 밝기, 가변저항
// [동작] ADC → analogWrite
// [배선] 가변저항 A0, LED D5-저항-GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); analogWriteRange(1023); pinMode(ledPin, OUTPUT)
// LOOP: ADC → analogWrite (해당 조건문과 처리 부분 복사).
// [수정] PWM 범위 명시; LoRa 결합 시 D5 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [시험 수정 구간] =====

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
const int ledPin = 14;  // D5 (GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);  // 코어 버전 무관하게 0~1023 고정
  pinMode(ledPin, OUTPUT);
  Serial.println("가변저항 → LED 밝기 조절 시작");
}


// ===== [5. LOOP] =====
void loop() {
  int raw = analogRead(A0);         // 0 ~ 1023
  analogWrite(ledPin, raw);         // 밝기 출력
  Serial.println("ADC: " + String(raw));
  delay(50);
}
