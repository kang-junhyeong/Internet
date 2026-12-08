// ============================================================
// [코드명] CH05_DigitalInput
// [패턴] 통합 참조본 — 터치 RGB 순환 (패턴 A 활성)
// [키워드] 터치, PIR, 자석 스위치, 토글, 디바운스, digitalRead
// [동작] 터치 하강에지 → 색 순환 (꺼짐→빨강→초록→파랑)
// [물리적 배선] 터치 D4, RGB D7/D8/D0
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: 터치 RGB 순환  → CH05_DigitalInput_A/CH05_DigitalInput_A.ino
//   B: PIR + LED     → CH05_DigitalInput_B/CH05_DigitalInput_B.ino
//   C: 자석 스위치    → CH05_DigitalInput_C/CH05_DigitalInput_C.ino
//   D: 터치 토글+디바운스 → CH05_DigitalInput_D/CH05_DigitalInput_D.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// ============================================================

// ===== [2. GLOBAL] =====
#define touchSensorPin 2  // D4(GPIO2) — 터치스위치
#define rLedPin       13  // D7(GPIO13) — R
#define gLedPin       15  // D8(GPIO15) — G
#define bLedPin       16  // D0(GPIO16) — B

// ===== [3. FUNCTION] =====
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

boolean lastTouch    = HIGH;
boolean currentTouch = HIGH;
int     touchInputNum = 0;

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  Serial.println("터치 RGB 순환 준비 (폴링, 하강에지)");
}

// ===== [5. LOOP] =====
void loop() {
  currentTouch = digitalRead(touchSensorPin);

  // 하강 에지: HIGH→LOW = 터치하는 순간
  if (lastTouch == HIGH && currentTouch == LOW) {
    touchInputNum++;
    if (touchInputNum == 4) touchInputNum = 0;
    RGBLED_Display(touchInputNum);
  }

  lastTouch = currentTouch;
  delay(10);
}
