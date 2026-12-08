// ============================================================
// CH05 / 패턴 A — 터치할 때마다 RGB 색 순환
// [키워드] 터치, 폴링, RGB, 하강에지
// [동작] 현재 상태 → 이전 상태 비교 → 카운트/색 변경
// [배선] 터치 OUT D4; RGB D7/D8/D0(저항), 공통 GND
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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 터치센서(D4) 터치할 때마다 색 순환 (꺼짐→빨강→초록→파랑→꺼짐)
// 결과: RGB LED 색 변경, 시리얼에 색 이름 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: touchSensorPin, rLedPin, gLedPin, bLedPin, lastTouch, currentTouch, touchInputNum
// FUNCTION: RGBLED_Display
// SETUP: Serial.begin(115200); pinMode 4개; RGBLED_Display(0)
// LOOP: 현재 상태 → 이전 상태 비교 → 카운트/색 변경
// [수정] 누름/뗌 조건, 카운트 범위, 색 변경. 인터럽트면 CH08 A.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define 수정
// 에지 방향 변경     → loop 내 lastTouch == HIGH && currentTouch == LOW 조건 수정
// 색 순서/종류 변경  → RGBLED_Display switch-case 수정
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
// [수정] 핀 변경 시 여기만 수정
#define touchSensorPin 2  // D4(GPIO2) — 터치스위치
// [주의] D4(GPIO2) = 온보드 LED와 공유 핀
#define rLedPin       13  // D7(GPIO13) — R
#define gLedPin       15  // D8(GPIO15) — G
#define bLedPin       16  // D0(GPIO16) — B
// [주의] bLedPin=16(D0)은 analogWrite 불가


// ===== [3. FUNCTION] =====
// [역할] 번호(0~3)에 따라 RGB LED 색 출력
// [주의] 공통음극: HIGH=켜짐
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


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 입력/출력 핀 초기화
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);  // 초기: 모두 끄기
  Serial.println("터치 RGB 순환 준비 (폴링, 하강에지)");
}


// ===== [5. LOOP] =====
void loop() {
  currentTouch = digitalRead(touchSensorPin);

  // [수정] 하강 에지: HIGH→LOW = 터치하는 순간. 상승 에지면 LOW→HIGH 조건으로 변경
  if (lastTouch == HIGH && currentTouch == LOW) {
    touchInputNum++;
    if (touchInputNum == 4) touchInputNum = 0; // [수정] 색 종류 수 변경 시 4 수정
    RGBLED_Display(touchInputNum);
  }

  lastTouch = currentTouch;
  delay(10);  // 간단한 디바운스
}
