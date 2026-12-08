// ============================================================
// CH05 / 패턴 D — 누를 때마다 LED 켜짐/꺼짐 토글
// [키워드] 터치 토글, 디바운스
// [동작] 에지 확인 → 시간 확인 → 상태 반전
// [배선] 터치 OUT D4, LED D5-저항-GND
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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 터치센서(D4) 터치할 때마다 토글
// 결과: D5 LED ON/OFF 교대, 시리얼에 "LED ON" / "LED OFF" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: touchPin, ledPin, lastTouchState, currentTouchState, ledToggle, lastDebounceTime, debounceDelay
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(touchPin, INPUT); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW)
// LOOP: 에지 확인 → 시간 확인 → 상태 반전 (해당 조건문과 처리 부분 복사).
// [수정] debounceDelay, 핀, 에지 수정.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define touchPin 2   // D4 — 터치스위치 (LOW=터치됨)
#define ledPin  14   // D5 — 외부 LED

boolean lastTouchState    = HIGH;
boolean currentTouchState = HIGH;
boolean ledToggle         = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 20;  // 20ms 디바운스


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("터치 토글 준비");
}


// ===== [5. LOOP] =====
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
