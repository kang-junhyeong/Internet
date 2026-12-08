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
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 1초마다 자동 순환)
// 결과: RGB LED 1초마다 꺼짐→빨강→초록→파랑→꺼짐 반복
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <Ticker.h>
// GLOBAL: rLedPin, gLedPin, bLedPin, rgbTicker, colorStep
// FUNCTION: RGBLED_Display, nextColor
// SETUP: Serial.begin(115200); pinMode 3개; RGBLED_Display(0); rgbTicker.attach(1.0, nextColor)
// LOOP: 비어있음 (Ticker가 백그라운드에서 처리)
// [수정] 주기/색 순서 변경. LCD와 D1/D2 충돌.
// [시험 조건 변경 → 수정 위치]
// 주기 변경          → rgbTicker.attach(1.0, nextColor) 의 1.0 수정 (초 단위)
// 색 순서/종류 변경  → RGBLED_Display switch-case 수정
// 핀 번호 변경       → 상단 #define 수정
// [주의] Ticker 콜백 내에서 delay() 금지
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Ticker.h>


// ===== [2. GLOBAL] =====
// [수정] 핀 변경 시 여기만 수정
#define rLedPin 13  // D7(GPIO13)
#define gLedPin 15  // D8(GPIO15)
#define bLedPin 16  // D0(GPIO16)

Ticker rgbTicker;
int colorStep = 0;  // 0=끄기 1=빨강 2=초록 3=파랑


// ===== [3. FUNCTION] =====
// [역할] 번호(0~3)에 따라 RGB LED 색 출력
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 1: digitalWrite(rLedPin,HIGH); digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,LOW);  break;
    case 2: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,HIGH); digitalWrite(bLedPin,LOW);  break;
    case 3: digitalWrite(rLedPin,LOW);  digitalWrite(gLedPin,LOW);  digitalWrite(bLedPin,HIGH); break;
    default: break;
  }
}

// [역할] Ticker 콜백 — 색상 단계 증가 및 RGB 갱신
// [주의] 콜백 내에서 delay() 금지
void nextColor() {
  colorStep++;
  if (colorStep == 4) colorStep = 0; // [수정] 색 종류 수 변경 시 4 수정
  RGBLED_Display(colorStep);
  Serial.println("색상 단계: " + String(colorStep));
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 출력 핀 초기화
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  // [수정] attach(초, 함수명). 1초마다 nextColor 호출
  rgbTicker.attach(1.0, nextColor);
  Serial.println("Ticker RGB 순환 시작");
}


// ===== [5. LOOP] =====
void loop() {
  // [공통] Ticker가 백그라운드에서 처리
}
