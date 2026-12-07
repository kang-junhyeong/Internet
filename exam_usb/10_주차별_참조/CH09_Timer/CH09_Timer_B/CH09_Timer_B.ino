// ============================================================
// CH09 / 패턴 B — 1초마다 RGB 순환
// [키워드] Ticker, RGB 순환
// [동작] attach → nextColor → RGB 출력
// [배선] RGB D1/D2/D3(저항), 공통 GND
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
#define rLedPin 5  // D1
#define gLedPin 4  // D2
#define bLedPin 0  // D3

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
