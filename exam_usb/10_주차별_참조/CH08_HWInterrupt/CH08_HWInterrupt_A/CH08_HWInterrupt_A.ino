// ============================================================
// CH08 / 패턴 A — 터치 인터럽트로 RGB 색 순환
// [키워드] 터치, FALLING, 인터럽트, RGB
// [동작] ISR 카운트 → loop 변화 확인 → RGB
// [배선] 터치 D4, RGB D7/D8/D0(저항), 공통 GND
// [물리적 배선 — 터치센서 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC → 3.3V
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: touchSensorPin, rLedPin, gLedPin, bLedPin, touchInputNum
// FUNCTION: touchOccur, RGBLED_Display
// SETUP: Serial.begin(115200); pinMode(touchSensorPin, INPUT); pinMode(rLedPin, OUTPUT); pinMode(gLedPin, OUTPUT); pinMode(bLedPin, OUTPUT); RGBLED_Display(0); attachInterrupt(...)
// LOOP: ISR 카운트 → loop 변화 확인 → RGB (해당 조건문과 처리 부분 복사).
// [수정] 에지/색 매핑 수정. ISR에서는 카운트만.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define touchSensorPin 2  // D4 (GPIO2) — 터치스위치
#define rLedPin       13  // D7 (GPIO13) — R
#define gLedPin       15  // D8 (GPIO15) — G
#define bLedPin       16  // D0 (GPIO16) — B
// ===== [수정 구간 끝] =====

volatile int touchInputNum = 0;  // ISR과 loop 공유 → volatile 필수

// 전방선언: IRAM_ATTR ISR은 attachInterrupt 호출 전에 선언 필요
void IRAM_ATTR touchOccur(void);


// ===== [3. FUNCTION] =====
void IRAM_ATTR touchOccur(void) {
  touchInputNum++;
  if (touchInputNum == 4) touchInputNum = 0;
  // ※ ISR 안에서 Serial.println 금지 → loop에서 출력
}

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


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);  // 초기: 모두 끄기

  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
  Serial.println("터치 인터럽트 RGB 순환 준비");
}


// ===== [5. LOOP] =====
void loop() {
  static int lastNum = -1;
  if (touchInputNum != lastNum) {
    lastNum = touchInputNum;
    RGBLED_Display(touchInputNum);
  }
  delay(10);
}
