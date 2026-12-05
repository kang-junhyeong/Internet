/*
 * ==================================================================
 * 코드명   : C4_06_SerialMenu_Control
 * 분류     : [자체] 12장 시리얼 통신 종합 — 시리얼 모니터 메뉴로 여러 장치 제어
 * 구현 기능: 시리얼 모니터에 번호 메뉴 표시 → 번호 입력으로 기능 선택, 값이 필요한 메뉴는 다음 줄로 값 입력
 *              1 LED 토글         2 LED 밝기(0~100%) → 값 입력       3 RGB 색 → "255,0,128" 또는 RED/GREEN/BLUE/OFF
 *              4 온습도 읽기      5 가변저항(A0) 읽기               6 자동 보고 ON/OFF (REPORT_MS 마다 T/H/A0)
 *              7 온보드 LED 깜빡임 ON/OFF                           0 현재 상태 보기      m 메뉴 다시 보기
 *              값 입력 중 q → 취소
 *            잘못된 번호/값은 안내 문구 출력 후 메뉴 유지.
 * 장/주차  : 12장 시리얼 통신 + 4·6·7장 / 12주
 * 출처     : 자체 제작 (시리얼 입력: original_code/CH12/CH12-01 readStringUntil 방식, DHT: CH15-02 교재판)
 * 준비 부품: NodeMCU 1, LED 1 + 220Ω, 캐소드 공통 RGB LED 1 + 220Ω 3, DHT22 1, 가변저항 1
 * 라이브러리: DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : LED D5(GPIO14)-220Ω-GND / RGB R=D1 G=D2 B=D3, 공통-GND / DHT22 DATA-D7(GPIO13)
 *            가변저항 양끝 3V·GND, 가운데-A0 / 온보드 LED D4(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1   /   2 → 50   /   3 → 255,0,128   /   3 → RED   /   4   /   6   /   9
 * 예상 출력: "LED : ON" / "LED 밝기 50% (PWM 512)" / "RGB = 255,0,128" / "온도 24.5 C, 습도 40.1 %"
 *            "자동 보고 ON (2초)" → "[보고] T=24.5 H=40.1 A0=512" / 9 → "없는 메뉴 번호입니다: 9"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 보고 주기 / [시험 수정 구간: 메뉴 처리] → 메뉴 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include "DHT.h"

// ===== [시험 수정 구간] =====
const int ledPin  = 14;               // D5 LED (PWM)
const int rLedPin = 5;                // D1 RGB 빨강
const int gLedPin = 4;                // D2 RGB 초록
const int bLedPin = 0;                // D3 RGB 파랑
const int DHTPin  = 13;               // D7 DHT22
#define DHTType DHT22
const int potPin  = A0;               // 가변저항
const int boardLed = LED_BUILTIN;     // D4 온보드 LED (LOW=켜짐)
const unsigned long REPORT_MS = 2000; // 자동 보고 주기
const unsigned long BLINK_MS = 500;   // 온보드 LED 깜빡임 주기
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

const int WAIT_NONE = 0;    // 메뉴 번호 대기
const int WAIT_BRIGHT = 1;  // 밝기 값 대기
const int WAIT_RGB = 2;     // RGB 값 대기
int waitState = WAIT_NONE;

boolean ledOn = false;      // LED 켜짐 여부
int brightPct = 100;        // LED 밝기 %
int rVal = 0, gVal = 0, bVal = 0; // RGB 값
boolean autoReport = false;
boolean blinkOn = false;
boolean boardLedState = false;
unsigned long lastReport = 0, lastBlink = 0;

// 메뉴 출력
void printMenu() {
  Serial.println();
  Serial.println("========== 메뉴 ==========");
  Serial.println(" 1 LED 토글        2 LED 밝기(%)");
  Serial.println(" 3 RGB 색          4 온습도 읽기");
  Serial.println(" 5 가변저항 읽기   6 자동 보고 ON/OFF");
  Serial.println(" 7 온보드 LED 깜빡임 ON/OFF");
  Serial.println(" 0 상태 보기       m 메뉴 다시 보기");
  Serial.println("==========================");
  Serial.print("번호 입력 > ");
}

// LED 출력 갱신 (켜짐 여부 + 밝기)
void applyLED() {
  int pwm = ledOn ? map(brightPct, 0, 100, 0, 1023) : 0;
  analogWrite(ledPin, pwm);
}

// RGB 출력 갱신 (0~255 → 0~1023)
void applyRGB() {
  analogWrite(rLedPin, map(rVal, 0, 255, 0, 1023));
  analogWrite(gLedPin, map(gVal, 0, 255, 0, 1023));
  analogWrite(bLedPin, map(bVal, 0, 255, 0, 1023));
}

// 0 이상 정수 문자열 검사
bool isUInt(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) if (!isDigit(s.charAt(i))) return false;
  return true;
}

// 온습도 읽어 출력
void printDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) Serial.println("DHT 센서 값을 읽는데 실패 !");
  else Serial.println("온도 " + String(t, 1) + " C, 습도 " + String(h, 1) + " %");
}

// 상태 출력
void printStatus() {
  Serial.println("LED " + String(ledOn ? "ON" : "OFF") + " / 밝기 " + String(brightPct) + "%");
  Serial.println("RGB = " + String(rVal) + "," + String(gVal) + "," + String(bVal));
  Serial.println("자동 보고 " + String(autoReport ? "ON" : "OFF") + " / 온보드 깜빡임 " + String(blinkOn ? "ON" : "OFF"));
  Serial.println("A0 = " + String(analogRead(potPin)));
}

// 밝기 값 입력 처리
void handleBright(String s) {
  if (!isUInt(s) || s.toInt() > 100) { Serial.println("0~100 사이 정수를 입력하세요 (q=취소)"); return; }
  brightPct = s.toInt();
  ledOn = true;
  applyLED();
  Serial.println("LED 밝기 " + String(brightPct) + "% (PWM " + String(map(brightPct, 0, 100, 0, 1023)) + ")");
  waitState = WAIT_NONE;
  Serial.print("번호 입력 > ");
}

// RGB 값 입력 처리: "R,G,B" 또는 색 이름
void handleRGB(String s) {
  String u = s; u.toUpperCase();
  if (u == "RED") { rVal = 255; gVal = 0; bVal = 0; }
  else if (u == "GREEN") { rVal = 0; gVal = 255; bVal = 0; }
  else if (u == "BLUE") { rVal = 0; gVal = 0; bVal = 255; }
  else if (u == "WHITE") { rVal = 255; gVal = 255; bVal = 255; }
  else if (u == "OFF") { rVal = 0; gVal = 0; bVal = 0; }
  else {
    int c1 = s.indexOf(',');
    int c2 = s.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) { Serial.println("형식: 255,0,128 또는 RED/GREEN/BLUE/WHITE/OFF (q=취소)"); return; }
    String rs = s.substring(0, c1), gs = s.substring(c1 + 1, c2), bs = s.substring(c2 + 1);
    rs.trim(); gs.trim(); bs.trim();
    if (!isUInt(rs) || !isUInt(gs) || !isUInt(bs) || rs.toInt() > 255 || gs.toInt() > 255 || bs.toInt() > 255) {
      Serial.println("각 값은 0~255 정수 (q=취소)"); return;
    }
    rVal = rs.toInt(); gVal = gs.toInt(); bVal = bs.toInt();
  }
  applyRGB();
  Serial.println("RGB = " + String(rVal) + "," + String(gVal) + "," + String(bVal));
  waitState = WAIT_NONE;
  Serial.print("번호 입력 > ");
}

// ===== [시험 수정 구간: 메뉴 처리] =====
// 메뉴 번호 처리
void handleMenu(String s) {
  if (s == "m" || s == "M" || s == "?") { printMenu(); return; }
  if (s == "1") { ledOn = !ledOn; applyLED(); Serial.println("LED : " + String(ledOn ? "ON" : "OFF")); }
  else if (s == "2") { waitState = WAIT_BRIGHT; Serial.print("밝기(0~100) 입력 > "); return; }
  else if (s == "3") { waitState = WAIT_RGB; Serial.print("R,G,B 또는 색 이름 입력 > "); return; }
  else if (s == "4") printDHT();
  else if (s == "5") { int v = analogRead(potPin); Serial.println("A0 = " + String(v) + " (" + String(v * 100 / 1023) + "%)"); }
  else if (s == "6") { autoReport = !autoReport; lastReport = millis(); Serial.println("자동 보고 " + String(autoReport ? "ON (" + String(REPORT_MS / 1000) + "초)" : "OFF")); }
  else if (s == "7") { blinkOn = !blinkOn; if (!blinkOn) digitalWrite(boardLed, HIGH); Serial.println("온보드 LED 깜빡임 " + String(blinkOn ? "ON" : "OFF")); }
  else if (s == "0") printStatus();
  else Serial.println("없는 메뉴 번호입니다: " + s);
  Serial.print("번호 입력 > ");
}
// ===== [메뉴 처리 끝] =====

// 1회 실행
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(boardLed, OUTPUT);
  digitalWrite(boardLed, HIGH);   // 온보드 LED 끄기
  analogWriteRange(1023);         // PWM 범위 명시 (코어 3.x 기본 255)
  applyLED();
  applyRGB();
  dht.begin();
  printMenu();
}

// 반복: 입력 처리 + 자동 보고 + 깜빡임
void loop() {
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) {
      Serial.println(s);   // 입력 에코
      if (waitState != WAIT_NONE && (s == "q" || s == "Q")) {
        waitState = WAIT_NONE;
        Serial.println("입력 취소");
        Serial.print("번호 입력 > ");
      }
      else if (waitState == WAIT_BRIGHT) handleBright(s);
      else if (waitState == WAIT_RGB) handleRGB(s);
      else handleMenu(s);
    }
  }

  if (autoReport && millis() - lastReport >= REPORT_MS) {
    lastReport = millis();
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    String th = (isnan(h) || isnan(t)) ? "T=ERR H=ERR" : ("T=" + String(t, 1) + " H=" + String(h, 1));
    Serial.println("[보고] " + th + " A0=" + String(analogRead(potPin)));
  }

  if (blinkOn && millis() - lastBlink >= BLINK_MS) {
    lastBlink = millis();
    boardLedState = !boardLedState;
    digitalWrite(boardLed, boardLedState ? LOW : HIGH);
  }
}
