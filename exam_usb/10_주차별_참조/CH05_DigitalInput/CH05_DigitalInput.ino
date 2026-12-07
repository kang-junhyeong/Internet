// ==============================================================
// [CH05 기능 구성표]
// ┌──────────┬─────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                            │ 분리파일     │
// ├──────────┼─────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 터치 하강에지(폴링) → RGB LED 순환              │ 없음         │
// │ 패턴 B   │ PIR HIGH감지 → LED ON/OFF (폴링)                │ 없음         │
// │ 패턴 C   │ 자석스위치 에지감지 → 시리얼 출력              │ 없음         │
// │ 패턴 D   │ 터치 토글 + millis 디바운스 → LED ON/OFF       │ 없음         │
// └──────────┴─────────────────────────────────────────────────┴──────────────┘
// 시험 전략: 터치 순환 → 패턴 A (인터럽트 버전: CH08 패턴 A)
//            PIR 감지 → 패턴 B  / 디바운스 필요: 패턴 D
// ==============================================================

// CH05_DigitalInput.ino — 디지털 입력 패턴 참조 (5장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ digitalRead(pin) → HIGH(1) or LOW(0)
//
// ─ 터치스위치: 터치=LOW (액티브 LOW), 평상시=HIGH
//     핀: D4 (GPIO2) ※ D4(GPIO2)는 부팅 스트래핑 핀 — HIGH 필요
//     → 평상시 HIGH이므로 부팅 OK
// ─ PIR (SEN0171): 움직임감지=HIGH, 대기=LOW
//     핀: D4 (GPIO2)   Vcc=3.3V
// ─ 자석스위치: 떨어짐=HIGH, 붙으면=LOW
//     핀: D5 (GPIO14)
//
// ─ 하강 에지 (HIGH→LOW): 터치하는 순간
// ─ 상승 에지 (LOW→HIGH): 터치를 떼는 순간
//
// ─ 에지 감지 (폴링): lastState 저장 → 현재값과 비교
//     하강: lastState==HIGH && currentState==LOW
//     상승: lastState==LOW  && currentState==HIGH
//
// ─ 디바운스: 에지 감지 후 20~50ms delay, 또는 millis() 기반
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// ─ RGB LED (캐소드 공통, 220Ω 직렬):
//     R=D1(GPIO5)  G=D2(GPIO4)  B=D3(GPIO0)
// ─ analogWrite 범위: 코어 2.x 기본 0~1023
// =====================================================================

// ============================================================
// [기능 조립 가이드: 터치스위치 폴링 에지 감지]
// 시험 키워드: "터치", "하강에지", "폴링", "lastState", "RGB 순환"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   #define touchSensorPin 2  // D4 — [수정] 다른 핀 가능
//               #define rLedPin 5  // D1 — [주의] LoRa+LCD 시 D7로 이동
//               boolean lastTouch = HIGH; boolean currentTouch = HIGH;
//               int touchInputNum = 0;
// [3. FUNCTION] void RGBLED_Display(int Num) { switch(Num) ... }
// [4. SETUP]    pinMode(touchSensorPin, INPUT); pinMode(r/g/b, OUTPUT);
// [5. LOOP]     currentTouch = digitalRead(touchSensorPin);
//               if (lastTouch==HIGH && currentTouch==LOW) { 순환 처리 }
//               lastTouch = currentTouch; delay(10);
//
// [수정 조건] 인터럽트 방식: → CH08 패턴 A (attachInterrupt FALLING)
// [수정 조건] 카운트 전송 (LoRa 과제14):
//   touchInputNum++ → loraSend(PEER_ADDR, String(touchInputNum));
// [주의] 터치스위치: 평상시 HIGH, 터치=LOW (액티브 LOW)
//        D4(GPIO2) 부팅 스트래핑 HIGH 필요 → 평상시 HIGH이므로 OK
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 터치할 때마다 RGB LED 순환 (끄기→빨강→초록→파랑→끄기)
//       폴링 방식, 하강 에지 감지
// 부품: 터치스위치 D4(GPIO2), RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0)
// 시리얼: 115200
// ================================================================

// ===== [시험 수정 구간] =====
#define touchSensorPin 2  // D4 (GPIO2) — 터치스위치
#define rLedPin        5  // D1 (GPIO5) — R
#define gLedPin        4  // D2 (GPIO4) — G
#define bLedPin        0  // D3 (GPIO0) — B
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
