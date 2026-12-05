/*
 * ==================================================================
 * 코드명   : IO09_SerialControlPanel
 * 분류     : [자체] 복합 응용 (교재 4-3 시리얼 LED, 4-5 시리얼 RGB, 7장 PWM/서보, 6장 센서 통합)
 * 구현 기능: 시리얼 명령 하나로 여러 장치를 제어하는 메뉴형 제어판. 모든 명령은 processCommand() 에서 처리
 *            LED ON / LED OFF          : 외부 LED 켜기/끄기
 *            PWM 값(0~1023)            : 외부 LED 밝기
 *            RGB 색이름                : RED GREEN BLUE YELLOW CYAN MAGENTA WHITE OFF
 *            RGB r,g,b (각 0~1023)     : RGB 혼합색 (예: RGB 1023,300,0)
 *            SERVO 각도(0~180)         : 서보 이동
 *            READ                      : 가변저항(A0) + DHT22 온습도 읽기
 *            AUTO 초 / AUTO 0          : READ 를 주기적으로 자동 출력 / 중지
 *            STATUS                    : 모든 장치 현재 상태,  HELP 또는 ? : 메뉴
 * 장/주차  : 4·6·7장 종합 / 복합
 * 출처     : 자체 제작 (참고: CH04_03_SerialLEDCtrl, CH04_05_SerialRGBCtrl, CH12_05_SerialFrame_LED_RGB, CH07_04_Servo_Lib)
 * 준비 부품: NodeMCU 1, LED 1, RGB LED(캐소드 공통) 1, 220Ω 4, 서보 SG90 1, 가변저항 1, DHT22 1
 * 라이브러리: Servo(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : ※ 서보가 D7 을 쓰므로 DHT22 를 D6 으로 이동 (표준 D7 과 충돌)
 *   | 부품      | 부품 핀     | NodeMCU                  |
 *   |-----------|-------------|--------------------------|
 *   | LED       | +           | D5 (GPIO14) -220Ω        |
 *   | RGB LED   | R / G / B   | D1 / D2 / D3 (각 220Ω), 공통 GND |
 *   | 서보 SG90 | 신호        | D7 (GPIO13), +는 VIN(5V) |
 *   | DHT22     | DATA        | D6 (GPIO12) ← 재배치     |
 *   | 가변저항  | 가운데      | A0                       |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)  (대소문자 구분 없음)
 * 입력 예시: LED ON / PWM 300 / RGB YELLOW / RGB 1023,0,500 / SERVO 90 / READ / AUTO 5 / STATUS
 * 예상 출력: > LED ON      → [OK] LED ON
 *            > SERVO 200   → [오류] 각도는 0~180
 *            > READ        → [READ] POT=512 (50%) | T=24.5C H=40.1%
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 / [시험 수정 구간: 명령 처리] → 명령 추가
 * 원본 대비: 해당 없음(자체 제작). analogWriteRange(1023) 명시
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
const int ledPin = 14;       // D5 외부 LED (ON/OFF, PWM)
const int rLedPin = 5;       // D1 RGB 빨강
const int gLedPin = 4;       // D2 RGB 초록
const int bLedPin = 0;       // D3 RGB 파랑
const int servoPin = 13;     // D7 서보
const int DHTPin = 12;       // D6 DHT22 (서보와 충돌 피해 D7→D6)
#define DHTType DHT22
const int varRPin = 0;       // A0 가변저항
// ===== [수정 구간 끝] =====

Servo myServo;
DHT dht(DHTPin, DHTType);

// 현재 상태 저장 (STATUS 출력용)
int ledValue = 0;            // LED PWM 값 (0=꺼짐, 1023=켜짐)
int rValue = 0, gValue = 0, bValue = 0; // RGB PWM 값
int servoAngleNow = 90;      // 서보 각도
unsigned long autoInterval = 0; // AUTO 주기(ms), 0 이면 끔
unsigned long lastAutoTime = 0;

// 메뉴 출력
void printHelp() {
  Serial.println("================ 제어판 명령 ================");
  Serial.println(" LED ON | LED OFF          외부 LED");
  Serial.println(" PWM 0~1023                외부 LED 밝기");
  Serial.println(" RGB RED|GREEN|BLUE|YELLOW|CYAN|MAGENTA|WHITE|OFF");
  Serial.println(" RGB r,g,b  (각 0~1023)    RGB 혼합색");
  Serial.println(" SERVO 0~180               서보 각도");
  Serial.println(" READ                      가변저항 + DHT22");
  Serial.println(" AUTO 초 | AUTO 0          자동 READ / 중지");
  Serial.println(" STATUS                    현재 상태");
  Serial.println(" HELP 또는 ?               이 메뉴");
  Serial.println("=============================================");
}

// 문자열이 0 이상의 정수인지 확인
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s[i])) return false;
  }
  return true;
}

// RGB PWM 출력 + 상태 저장
void setRGB(int r, int g, int b) {
  rValue = r; gValue = g; bValue = b;
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}

// 센서 읽어서 출력
void readSensors() {
  int pot = analogRead(varRPin);
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  String msg = "[READ] POT=" + String(pot) + " (" + String(map(pot, 0, 1023, 0, 100)) + "%) | ";
  if (isnan(h) || isnan(t)) msg += "DHT22 읽기 실패";
  else msg += "T=" + String(t, 1) + "C H=" + String(h, 1) + "%";
  Serial.println(msg);
}

// 상태 출력
void printStatus() {
  Serial.println("[STATUS] LED=" + String(ledValue) + (ledValue == 0 ? "(OFF)" : "")
                 + " | RGB=" + String(rValue) + "," + String(gValue) + "," + String(bValue)
                 + " | SERVO=" + String(servoAngleNow) + "도"
                 + " | AUTO=" + (autoInterval == 0 ? String("OFF") : String(autoInterval / 1000) + "s"));
}

// ===== [시험 수정 구간: 명령 처리] =====
// 한 줄 명령을 해석해서 실행 (명령어 + 공백 + 인자)
void processCommand(String cmd) {
  cmd.trim();                // \r, 앞뒤 공백 제거
  cmd.toUpperCase();         // 대소문자 구분 없이
  if (cmd.length() == 0) return;
  Serial.println("> " + cmd);

  int sp = cmd.indexOf(' ');                       // 첫 공백 위치
  String head = (sp < 0) ? cmd : cmd.substring(0, sp);  // 명령어
  String arg  = (sp < 0) ? "" : cmd.substring(sp + 1);  // 인자
  arg.trim();

  if (head == "HELP" || head == "?") {
    printHelp();
  }
  else if (head == "LED") {
    if (arg == "ON")       { ledValue = 1023; analogWrite(ledPin, ledValue); Serial.println("[OK] LED ON"); }
    else if (arg == "OFF") { ledValue = 0;    analogWrite(ledPin, ledValue); Serial.println("[OK] LED OFF"); }
    else Serial.println("[오류] LED ON 또는 LED OFF");
  }
  else if (head == "PWM") {
    if (isNumber(arg) && arg.toInt() <= 1023) {
      ledValue = arg.toInt();
      analogWrite(ledPin, ledValue);
      Serial.println("[OK] LED 밝기 " + String(ledValue) + " (" + String(map(ledValue, 0, 1023, 0, 100)) + "%)");
    } else Serial.println("[오류] PWM 값은 0~1023");
  }
  else if (head == "RGB") {
    int c1 = arg.indexOf(',');
    int c2 = arg.indexOf(',', c1 + 1);
    if (c1 > 0 && c2 > c1) {                       // RGB r,g,b 형식
      String rs = arg.substring(0, c1);  rs.trim();
      String gs = arg.substring(c1 + 1, c2); gs.trim();
      String bs = arg.substring(c2 + 1); bs.trim();
      if (isNumber(rs) && isNumber(gs) && isNumber(bs)
          && rs.toInt() <= 1023 && gs.toInt() <= 1023 && bs.toInt() <= 1023) {
        setRGB(rs.toInt(), gs.toInt(), bs.toInt());
        Serial.println("[OK] RGB " + String(rValue) + "," + String(gValue) + "," + String(bValue));
      } else Serial.println("[오류] RGB r,g,b 각 0~1023");
    }
    else if (arg == "RED")     { setRGB(1023, 0, 0);       Serial.println("[OK] RGB RED"); }
    else if (arg == "GREEN")   { setRGB(0, 1023, 0);       Serial.println("[OK] RGB GREEN"); }
    else if (arg == "BLUE")    { setRGB(0, 0, 1023);       Serial.println("[OK] RGB BLUE"); }
    else if (arg == "YELLOW")  { setRGB(1023, 1023, 0);    Serial.println("[OK] RGB YELLOW"); }
    else if (arg == "CYAN")    { setRGB(0, 1023, 1023);    Serial.println("[OK] RGB CYAN"); }
    else if (arg == "MAGENTA") { setRGB(1023, 0, 1023);    Serial.println("[OK] RGB MAGENTA"); }
    else if (arg == "WHITE")   { setRGB(1023, 1023, 1023); Serial.println("[OK] RGB WHITE"); }
    else if (arg == "OFF")     { setRGB(0, 0, 0);          Serial.println("[OK] RGB OFF"); }
    else Serial.println("[오류] RGB 색이름 또는 RGB r,g,b");
  }
  else if (head == "SERVO") {
    if (isNumber(arg) && arg.toInt() <= 180) {
      servoAngleNow = arg.toInt();
      myServo.write(servoAngleNow);
      Serial.println("[OK] SERVO " + String(servoAngleNow) + "도");
    } else Serial.println("[오류] 각도는 0~180");
  }
  else if (head == "READ") {
    readSensors();
  }
  else if (head == "AUTO") {
    if (isNumber(arg)) {
      autoInterval = arg.toInt() * 1000UL;
      lastAutoTime = millis();
      if (autoInterval == 0) Serial.println("[OK] 자동 출력 중지");
      else Serial.println("[OK] " + arg + "초마다 자동 READ");
    } else Serial.println("[오류] AUTO 초 (0 = 중지)");
  }
  else if (head == "STATUS") {
    printStatus();
  }
  else {
    Serial.println("[오류] 알 수 없는 명령: " + head + "  (HELP 입력)");
  }
}
// ===== [명령 처리 구간 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWriteRange(1023);    // PWM 0~1023
  analogWrite(ledPin, 0);
  setRGB(0, 0, 0);
  myServo.attach(servoPin, 500, 2400);
  myServo.write(servoAngleNow);
  dht.begin();
  Serial.println();
  printHelp();
}

void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n'); // 한 줄 읽기
    processCommand(rcvString);
  }
  if (autoInterval > 0 && millis() - lastAutoTime >= autoInterval) {
    lastAutoTime = millis();
    readSensors();
  }
}
