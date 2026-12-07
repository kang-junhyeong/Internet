// ============================================================
// CH09 / 패턴 B — 1초마다 RGB 순환
// [키워드] Ticker, RGB 순환
// [동작] attach → nextColor → RGB 출력
// [배선] RGB D7/D8/D0(저항), 공통 GND
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: rLedPin, gLedPin, bLedPin, rgbTicker, colorStep
// FUNCTION: RGBLED_Display, nextColor
// SETUP: Serial.begin(115200); pinMode(rLedPin, OUTPUT); pinMode(gLedPin, OUTPUT); pinMode(bLedPin, OUTPUT); RGBLED_Display(0); rgbTicker.attach(1.0, nextColor)
// LOOP: attach → nextColor → RGB 출력 (해당 조건문과 처리 부분 복사).
// [수정] 주기/색 순서 변경. LCD와 D1/D2 충돌.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>


// ===== [2. GLOBAL] =====
#define rLedPin 13  // D7
#define gLedPin 15  // D8
#define bLedPin 16  // D0

Ticker rgbTicker;
int colorStep = 0;  // 0=끄기 1=빨강 2=초록 3=파랑


// ===== [3. FUNCTION] =====
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 1: digitalWrite(rLedPin,HIGH); digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 2: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,HIGH); digitalWrite(bLedPin,LOW);  break;
    case 3: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,HIGH); break;
    default: break;
  }
}

void nextColor() {
  colorStep++;
  if (colorStep == 4) colorStep = 0;
  RGBLED_Display(colorStep);
  Serial.println("색상 단계: " + String(colorStep));
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  rgbTicker.attach(1.0, nextColor);  // 1초마다 nextColor 호출
  Serial.println("Ticker RGB 순환 시작");
}


// ===== [5. LOOP] =====
void loop() {
  // Ticker가 백그라운드에서 처리
}
