/*
 * ==================================================================
 * 코드명   : IT03_ISRModeChangeLCD
 * 분류     : [자체] 복합 응용 (교재 8장 인터럽트 + 10장 LCD + 4장 LED/RGB)
 * 구현 기능: 버튼 인터럽트로 4가지 모드를 순환, 현재 모드를 LCD 와 시리얼에 표시
 *            모드 0 OFF       : 모두 끔
 *            모드 1 LED ON    : 외부 LED 켜짐
 *            모드 2 LED BLINK : 외부 LED 0.5초 깜빡임
 *            모드 3 RGB CYCLE : RGB LED 가 R→G→B 1초 간격 순환
 *            시리얼로 0~3 입력해도 모드 변경
 * 장/주차  : 8장 인터럽트 + 10장 I2C LCD / 복합
 * 출처     : 자체 제작 (참고: CH08_06_TouchRGB, CH04_04_RGBSequence, CH10_03_LCDCounter)
 * 준비 부품: NodeMCU 1, 터치센서 1, LED 1, RGB LED(캐소드 공통) 1, 220Ω 4, I2C LCD 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : ※ LCD 가 D1/D2 를 쓰므로 RGB 를 표준(D1/D2/D3) 에서 D6/D7/D8 로 재배치
 *   | 부품      | 부품 핀     | NodeMCU                         |
 *   |-----------|-------------|---------------------------------|
 *   | I2C LCD   | SDA / SCL   | D2 (GPIO4) / D1 (GPIO5), VCC=VIN |
 *   | 터치센서  | SIG         | D4 (GPIO2)                      |
 *   | LED       | +           | D5 (GPIO14) -220Ω               |
 *   | RGB LED   | R / G / B   | D6 (GPIO12) / D7 (GPIO13) / D8 (GPIO15) 각 220Ω ← 재배치 |
 *   |           | 공통(-)     | GND                             |
 *   ※ D8(GPIO15)은 부팅 시 LOW 필요 — LED+저항→GND 는 문제 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (버튼 누름)  /  3
 * 예상 출력: LCD "Mode: 2" / "LED BLINK"    시리얼 "[모드 변경] 2 : LED BLINK"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 핀, 주기
 * 원본 대비: 해당 없음(자체 제작)
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 0x27 (안 되면 0x3F)
const int buttonPin = 2;     // D4 터치센서/버튼
#define PRESSED LOW          // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const int ledPin = 14;       // D5 LED
const int rLedPin = 12;      // D6 RGB 빨강 (LCD 때문에 재배치)
const int gLedPin = 13;      // D7 RGB 초록
const int bLedPin = 15;      // D8 RGB 파랑
const unsigned long BLINK_MS = 500;    // 모드2 깜빡임 주기
const unsigned long RGB_MS = 1000;     // 모드3 색 변경 주기
const unsigned long DEBOUNCE_MS = 250; // 채터링 무시
// ===== [수정 구간 끝] =====

String modeName[4] = {"OFF", "LED ON", "LED BLINK", "RGB CYCLE"};
volatile int mode = 0;                 // 현재 모드 (ISR 에서 변경)
volatile boolean modeFlag = true;      // 모드 바뀜 (처음 한 번 표시)
volatile unsigned long lastISRTime = 0;

unsigned long lastTime = 0;            // 깜빡임/RGB 용
boolean blinkState = false;
int colorSelect = 0;                   // 0:R 1:G 2:B

// 버튼 ISR: 모드 증가 + 플래그
void IRAM_ATTR buttonISR() {
  unsigned long now = millis();
  if (now - lastISRTime > DEBOUNCE_MS) {
    lastISRTime = now;
    mode = (mode + 1) % 4;
    modeFlag = true;
  }
}

// RGB 3색 출력
void RGBLED_Set(int r, int g, int b) {
  digitalWrite(rLedPin, r);
  digitalWrite(gLedPin, g);
  digitalWrite(bLedPin, b);
}

// LCD 한 줄 출력 (공백으로 잔상 제거)
void lcdPrintLine(int row, String text) {
  while (text.length() < 16) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  RGBLED_Set(LOW, LOW, LOW);

  lcd.init();
  lcd.backlight();

  if (PRESSED == LOW) pinMode(buttonPin, INPUT_PULLUP);
  else pinMode(buttonPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, (PRESSED == HIGH) ? RISING : FALLING);
  Serial.println();
  Serial.println("===== 인터럽트 모드 변경 (0~3 입력 가능) =====");
}

void loop() {
  // 1) 시리얼로 모드 지정
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() == 1 && rcvString[0] >= '0' && rcvString[0] <= '3') {
      mode = rcvString.toInt();
      modeFlag = true;
    }
  }

  // 2) 모드가 바뀌었으면 출력 초기화 + 표시
  if (modeFlag) {
    modeFlag = false;
    int m = mode;
    digitalWrite(ledPin, LOW);
    RGBLED_Set(LOW, LOW, LOW);
    blinkState = false;
    colorSelect = 0;
    lastTime = millis() - RGB_MS;      // 모드3 진입 즉시 첫 색 표시
    lcdPrintLine(0, "Mode: " + String(m));
    lcdPrintLine(1, modeName[m]);
    Serial.println("[모드 변경] " + String(m) + " : " + modeName[m]);
  }

  // 3) 모드별 동작 (delay 없이)
  switch (mode) {
    case 0:
      break;
    case 1:
      digitalWrite(ledPin, HIGH);
      break;
    case 2:
      if (millis() - lastTime >= BLINK_MS) {
        lastTime = millis();
        blinkState = !blinkState;
        digitalWrite(ledPin, blinkState);
      }
      break;
    case 3:
      if (millis() - lastTime >= RGB_MS) {
        lastTime = millis();
        if (colorSelect == 0) RGBLED_Set(HIGH, LOW, LOW);
        if (colorSelect == 1) RGBLED_Set(LOW, HIGH, LOW);
        if (colorSelect == 2) RGBLED_Set(LOW, LOW, HIGH);
        colorSelect = (colorSelect + 1) % 3;
      }
      break;
  }
}
