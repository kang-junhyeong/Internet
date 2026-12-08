// ============================================================
// CH05_DigitalInput — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: 터치, 폴링, RGB, 하강에지 → CH05_DigitalInput_A/CH05_DigitalInput_A.ino
// B: PIR, 움직임, LED → CH05_DigitalInput_B/CH05_DigitalInput_B.ino
// C: 자석 스위치, 상태 변화 → CH05_DigitalInput_C/CH05_DigitalInput_C.ino
// D: 터치 토글, 디바운스 → CH05_DigitalInput_D/CH05_DigitalInput_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// [실행 방법] 각 패턴 폴더 참조 (CH05_DigitalInput_A / B / C / D)
// ============================================================

#define touchSensorPin 2  // D4 (GPIO2) — 터치스위치
#define rLedPin       13  // D7 (GPIO13) — R
#define gLedPin       15  // D8 (GPIO15) — G
#define bLedPin       16  // D0 (GPIO16) — B
// ===== [수정 구간 끝] =====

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

boolean lastTouch    = HIGH;  // 이전 터치 상태 (평상시 HIGH)
boolean currentTouch = HIGH;
int     touchInputNum = 0;    // 0=끄기 1=빨강 2=초록 3=파랑

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);  // 초기: 모두 끄기
  Serial.println("터치 RGB 순환 준비 (폴링, 하강에지)");
}

void loop() {
  currentTouch = digitalRead(touchSensorPin);

  // 하강 에지: HIGH→LOW = 터치하는 순간
  if (lastTouch == HIGH && currentTouch == LOW) {
    touchInputNum++;
    if (touchInputNum == 4) touchInputNum = 0;
    RGBLED_Display(touchInputNum);
  }

  lastTouch = currentTouch;
  delay(10);  // 간단한 디바운스
}


// ================================================================
// 패턴 B (비활성)
// 용도: PIR 감지 → LED ON / 감지 없으면 LED OFF. 폴링 방식.
// 부품: PIR D4(GPIO2), 외부 LED D5(GPIO14)
// ================================================================
/*
#define pirPin  2   // D4 — PIR (HIGH=감지)
#define ledPin 14   // D5 — 외부 LED (HIGH=켜짐)

void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("PIR 대기 중...");
}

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
*/


// ================================================================
// 패턴 C (비활성)
// 용도: 자석스위치 감지 → 시리얼 출력
//       HIGH=자석 떨어짐(열림), LOW=자석 붙음(닫힘)
// 부품: 자석스위치 D5(GPIO14)
// ================================================================
/*
#define magnetPin 14  // D5 (GPIO14) — 자석스위치

boolean lastMagnet    = HIGH;
boolean currentMagnet = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(magnetPin, INPUT);
  Serial.println("자석스위치 모니터링 시작");
}

void loop() {
  currentMagnet = digitalRead(magnetPin);

  if (lastMagnet == HIGH && currentMagnet == LOW) {
    Serial.println("자석 붙음 (닫힘)");
  } else if (lastMagnet == LOW && currentMagnet == HIGH) {
    Serial.println("자석 떨어짐 (열림)");
  }

  lastMagnet = currentMagnet;
  delay(50);
}
*/


// ================================================================
// 패턴 D (비활성)
// 용도: 터치 토글 — 한번 터치 → LED ON, 다시 터치 → LED OFF
//       디바운스 20ms (millis 기반)
// 부품: 터치스위치 D4(GPIO2), 외부 LED D5(GPIO14)
// ================================================================
/*
#define touchPin 2   // D4 — 터치스위치 (LOW=터치됨)
#define ledPin  14   // D5 — 외부 LED

boolean lastTouchState    = HIGH;
boolean currentTouchState = HIGH;
boolean ledToggle         = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 20;  // 20ms 디바운스

void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("터치 토글 준비");
}

void loop() {
  currentTouchState = digitalRead(touchPin);

  // 하강 에지 감지 + millis 디바운스
  if (lastTouchState == HIGH && currentTouchState == LOW) {
    if (millis() - lastDebounceTime > debounceDelay) {
      lastDebounceTime = millis();
      ledToggle = !ledToggle;
      digitalWrite(ledPin, ledToggle ? HIGH : LOW);
      Serial.println(ledToggle ? "LED ON" : "LED OFF");
    }
  }

  lastTouchState = currentTouchState;
  delay(10);
}
*/
