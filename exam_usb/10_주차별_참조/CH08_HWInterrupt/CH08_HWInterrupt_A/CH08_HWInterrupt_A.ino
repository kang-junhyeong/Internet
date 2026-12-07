// ================================================================
// 코드명   : CH08_HWInterrupt_A
// 용도     : 터치스위치 FALLING 인터럽트 → RGB LED 순환
//             IRAM_ATTR ISR, volatile 변수, 전방선언 포함
// 원본     : CH08_HWInterrupt.ino 패턴 A
// 수정할곳 : touchSensorPin(2), RGB 핀 (#define), 순환 범위
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: 하드웨어 인터럽트 (안전한 플래그 방식)]
// 시험 키워드: "IRAM_ATTR", "FALLING", "volatile", "전방선언", "RGB 순환"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   volatile int touchInputNum = 0;  // [필수] volatile
//               void IRAM_ATTR touchOccur(void);  // [필수] 전방선언
// [3. FUNCTION] void IRAM_ATTR touchOccur(void) { touchInputNum++; if==4→0; }
//               // [주의] Serial·delay·Wire 절대 금지
// [4. SETUP]    attachInterrupt(digitalPinToInterrupt(pin), touchOccur, FALLING);
// [5. LOOP]     static int lastNum = -1;
//               if (touchInputNum != lastNum) { lastNum=touchInputNum; RGBLED_Display(); }
//
// [수정 조건] FALLING → RISING (PIR), CHANGE (눌림+뗌)
// [연동 수정] RGB 핀을 D7/D8/D3으로 이동 시:
//   #define rLedPin 13  #define gLedPin 15  #define bLedPin 0
// [주의] 반드시 전방선언 → void IRAM_ATTR touchOccur(void); (attachInterrupt 전에)
// ============================================================

// ===== [시험 수정 구간] =====
#define touchSensorPin 2  // D4 (GPIO2) — 터치스위치
#define rLedPin        5  // D1 (GPIO5) — R
#define gLedPin        4  // D2 (GPIO4) — G
#define bLedPin        0  // D3 (GPIO0) — B
// ===== [수정 구간 끝] =====

volatile int touchInputNum = 0;  // ISR과 loop 공유 → volatile 필수

// 전방선언: IRAM_ATTR ISR은 attachInterrupt 호출 전에 선언 필요
void IRAM_ATTR touchOccur(void);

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

void loop() {
  static int lastNum = -1;
  if (touchInputNum != lastNum) {
    lastNum = touchInputNum;
    RGBLED_Display(touchInputNum);
  }
  delay(10);
}
