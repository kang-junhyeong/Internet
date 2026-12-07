// ============================================================
// CH05 / 패턴 B — 움직임 감지 시 LED ON
// [키워드] PIR, 움직임, LED
// [동작] digitalRead → HIGH 여부 → LED
// [배선] PIR OUT D4, LED D5-저항-GND
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: pirPin, ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(pirPin, INPUT); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW)
// LOOP: digitalRead → HIGH 여부 → LED (해당 조건문과 처리 부분 복사).
// [수정] 감지 논리/핀 변경. LoRa 결합 시 D5 충돌.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // D4 — PIR (HIGH=감지)
#define ledPin 14   // D5 — 외부 LED (HIGH=켜짐)


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("PIR 대기 중...");
}


// ===== [5. LOOP] =====
void loop() {
  int pirState = digitalRead(pirPin);
  if (pirState == HIGH) {
    digitalWrite(ledPin, HIGH);
    Serial.println("움직임 감지! LED ON");
  } else {
    digitalWrite(ledPin, LOW);
    // Serial.println("대기 중...");
  }
  delay(100);
}
