/*
 * ==================================================================
 * 코드명   : S03_P2_EdgeInterruptRGB
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET03 문제 2  ※ 과제 15주(1)의 에지 선택 부분(수면 제외) + 과제 10주
 * 구현 기능: 하드웨어 인터럽트 에지 선택으로 RGB LED 색 순차 변경
 *            부팅 시 빨간색 ON (모드 없음 = 인터럽트 미등록)
 *            시리얼 1 → FALLING(터치할 때) / 2 → RISING(뗄 때) / 3 → CHANGE(둘 다) / 0 → 인터럽트 해제
 *            인터럽트마다 RED → GREEN → BLUE → WHITE → OFF → RED … 변경, "COLOR: GREEN (INT 2)" 출력
 *            ISR 은 플래그·횟수만 변경(디바운스 200ms), 색 변경·출력은 loop 에서
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주 + 4장 RGB LED
 * 출처     : 자체 작성 — SET03/PROBLEM.md, task/15.png(과제 15주(1)), task/10.png(과제 10주),
 *            attachInterrupt/digitalPinToInterrupt 사용법 교재 8장, RGBLED_Display() 함수명 교재 4장
 * 준비 부품: NodeMCU 1, 터치스위치(IM120710023) 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW) — 리셋 순간 터치 금지(D4 부팅 핀)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)  (과제 15주 지정)
 * 입력 예시: 1 / 2 / 3 / 0
 * 예상 출력: 부팅 → COLOR: RED (기본)
 *            1 → MODE: FALLING  → (터치) COLOR: GREEN (INT 1) → (터치) COLOR: BLUE (INT 2)
 *            2 → MODE: RISING   → (뗄 때) COLOR: WHITE (INT 3)
 *            3 → MODE: CHANGE   → (터치) COLOR: OFF (INT 4) (뗌) COLOR: RED (INT 5)
 *            0 → MODE: NONE (인터럽트 해제)    abc → 잘못된 입력: abc (0~3)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → TOUCH_PIN, RGB 핀, 색 순서 배열, DEBOUNCE_MS
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define TOUCH_PIN D4          // 터치스위치 S (인터럽트 가능 핀: D1~D8, D0 불가)
#define RED_PIN   D1
#define GREEN_PIN D2
#define BLUE_PIN  D3
#define LED_ON  HIGH          // 캐소드 공통
#define LED_OFF LOW
const unsigned long DEBOUNCE_MS = 200;      // 인터럽트 떨림 무시(ms)
const int COLOR_NUM = 5;
String colorName[COLOR_NUM] = {"RED", "GREEN", "BLUE", "WHITE", "OFF"};
int colorR[COLOR_NUM] = {1, 0, 0, 1, 0};
int colorG[COLOR_NUM] = {0, 1, 0, 1, 0};
int colorB[COLOR_NUM] = {0, 0, 1, 1, 0};
// ===== [수정 구간 끝] =====

volatile boolean intFlag = false;          // ISR → loop 플래그
volatile unsigned long intCount = 0;       // 인터럽트 횟수
volatile unsigned long lastIntTime = 0;    // 마지막 인터럽트 시각 (디바운스)
int colorIndex = 0;                        // 현재 색 번호 (0 = RED)
String modeName = "NONE";

// ISR: 플래그·횟수만 변경 (Serial, delay 금지)
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastIntTime > DEBOUNCE_MS) {
    lastIntTime = now;
    intCount++;
    intFlag = true;
  }
}

// RGB LED 표시 (1=켜짐)
void RGBLED_Display(int r, int g, int b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// 현재 색 번호로 LED 표시
void showColor() {
  RGBLED_Display(colorR[colorIndex], colorG[colorIndex], colorB[colorIndex]);
}

// 인터럽트 모드 변경 (기존 등록 해제 후 새로 등록)
void setMode(int mode) {
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  if (mode == 1) { attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING); modeName = "FALLING"; }
  else if (mode == 2) { attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, RISING); modeName = "RISING"; }
  else if (mode == 3) { attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, CHANGE); modeName = "CHANGE"; }
  else modeName = "NONE";
  intFlag = false;
  if (mode == 0) Serial.println("MODE: NONE (인터럽트 해제)");
  else Serial.println("MODE: " + modeName);
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  colorIndex = 0;
  showColor();                      // 기본 빨간색
  delay(200);
  Serial.println();
  Serial.println("COLOR: RED (기본)");
  Serial.println("입력: 1=FALLING 2=RISING 3=CHANGE 0=해제");
}

void loop() {
  // 1) 인터럽트 발생 → 다음 색
  if (intFlag) {
    intFlag = false;
    colorIndex = (colorIndex + 1) % COLOR_NUM;
    showColor();
    Serial.println("COLOR: " + colorName[colorIndex] + " (INT " + String(intCount) + ")");
  }

  // 2) 모드 선택
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "0" || cmd == "1" || cmd == "2" || cmd == "3") setMode(cmd.toInt());
    else if (cmd.length() > 0) Serial.println("잘못된 입력: " + cmd + " (0~3)");
  }
}
