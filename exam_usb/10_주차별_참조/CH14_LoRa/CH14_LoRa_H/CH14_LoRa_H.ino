// ============================================================
// CH14 / 패턴 H — 받은 카운트 표시/색 변경, reset 처리 후 회신
// [키워드] LoRa, 터치 카운트, LCD, RGB, reset
// [동작] 수신 → reset 여부 → 표시/색 → 응답
// [배선] LoRa D5/D6 3V3/GND; LCD D1/D2; RGB R D7 G D8 B D3(저항), 공통 GND
// [물리적 배선 — LoRa RYLR896]
// 모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//   NC   → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [물리적 배선 — I2C LCD 16×2 (주소 0x27)]
// 뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:
//   GND → GND
//   VCC → 5V (NodeMCU VIN 또는 외부 5V) ← 3.3V 불가한 경우 있음
//   SDA → D2(GPIO4)
//   SCL → D1(GPIO5)
// [주의] 대부분의 I2C LCD 모듈은 5V 필요; SDA/SCL은 3.3V 신호 허용
// [물리적 배선 — RGB LED 5mm 공통음극 (이 파일: R=D7 G=D8 B=D3)]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
//   R 양극 → 220Ω 저항 → D7(GPIO13)
//   GND(가장 긴 다리) → GND
//   G 양극 → 220Ω 저항 → D8(GPIO15)
//   B 양극 → 220Ω 저항 → D3(GPIO0)  ← 이 파일 전용; 부팅 시 HIGH 필요(풀업 확인)
// [공통] LoRa_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LoRa_Common.h", <Wire.h>, <LiquidCrystal_I2C.h>
// GLOBAL: lcd, PIN_R/G/B, count; 주소 3개
// FUNCTION: setRGB, showCount
// SETUP: Serial.begin; analogWriteRange; lcd.init/backlight; RGB pinMode; loraSetup
// LOOP: 수신 후 reset이면 초기화/회신, 아니면 count=rx.toInt(); showCount(count);
// [수정] 1183→1184; 색 매핑 showCount, PWM 범위 255; D3/D8 부팅 레벨 확인. 상대 I.
// [선택/제외] LCD만이면 RGB 핀, 초기화, setRGB, showCount 색 분기와 reset LED 부분 제거.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 1183 // [수정] 내 주소
#define PEER_ADDRESS 1184 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define PIN_R 13   // D7(GPIO13) RGB 빨강 — LCD D1/D2와 충돌 방지
#define PIN_G 15   // D8(GPIO15) RGB 초록 — 부팅시 LOW 필요 (캐소드공통+저항은 OK)
#define PIN_B 0    // D3(GPIO0)  RGB 파랑 — 부팅시 HIGH 필요 (캐소드공통+저항은 OK)
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(0x27, 16, 2);  // [수정] 주소 0x27 또는 0x3F

int count = 0;


// ===== [3. FUNCTION] =====
void setRGB(int r, int g, int b) {
  // [주의] 코어 2.x: 0~1023 / 코어 3.x: 0~255 기본 → setup에 analogWriteRange(255) 추가
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Count: " + String(n));
  // ===== [시험 수정 구간: 색 매핑] =====
  // [수정] 카운트 값에 따른 색 변경 조건 조정
  if      (n % 4 == 1) setRGB(255,   0,   0);  // 빨강
  else if (n % 4 == 2) setRGB(  0, 255,   0);  // 초록
  else if (n % 4 == 3) setRGB(  0,   0, 255);  // 파랑
  else                 setRGB(  0,   0,   0);  // 꺼짐 (n%4==0)
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  analogWriteRange(255);        // [권장] 코어 버전 무관하게 0~255 통일
  lcd.init(); lcd.backlight();  // LCD I2C 초기화
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);              // 시작 시 RGB 꺼짐
  loraSetup();                  // LoRa 공통 함수 호출
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  // ===== [시험 수정 구간: 수신 처리] =====
  if (rx == "reset") {           // [수정] reset 명령어 변경 가능
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear(); lcd.setCursor(0,0); lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");  // [수정] 응답 메시지 변경 가능
  } else {
    count = rx.toInt();          // [수정] 정수 외 형식이면 파싱 방법 변경
    showCount(count);
  }
  // ===== [수정 구간 끝] =====
}

// ================================================================

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MY_ADDRESS 1183 // [수정] 내 주소
#define PEER_ADDRESS 1184 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#ifndef MY_ADDRESS
#define MY_ADDRESS   115    // [수정] 이 보드 주소 (A=게이트웨이 보통 116, B=엔드노드 보통 115)
#endif
#ifndef PEER_ADDRESS
#define PEER_ADDRESS 116    // [수정] 상대방 주소
#endif
#ifndef NETWORK_ID
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#endif
// ===== [수정 구간 끝] =====

#ifndef RxPin
#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#endif
#ifndef TxPin
#define TxPin 14            // D5(GPIO14) → LoRa RXD
#endif
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

// AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본 — 수정 금지)
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// LoRa 초기 설정 (AT 명령 순서 고정 — 수정 금지)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 수신 → payload 반환. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
// (기본값: MY_ADDRESS=115, PEER_ADDRESS=116 — 과제14: MY_ADDRESS=1183, PEER_ADDRESS=1184)
#define PIN_R 13   // D7(GPIO13) RGB 빨강 — LCD D1/D2와 충돌 방지
#define PIN_G 15   // D8(GPIO15) RGB 초록 — 부팅시 LOW 필요 (캐소드공통+저항은 OK)
#define PIN_B 0    // D3(GPIO0)  RGB 파랑 — 부팅시 HIGH 필요 (캐소드공통+저항은 OK)
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(0x27, 16, 2);  // [수정] 주소 0x27 또는 0x3F

int count = 0;

void setRGB(int r, int g, int b) {
  // [주의] 코어 2.x: 0~1023 / 코어 3.x: 0~255 기본 → setup에 analogWriteRange(255) 추가
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Count: " + String(n));
  // ===== [시험 수정 구간: 색 매핑] =====
  // [수정] 카운트 값에 따른 색 변경 조건 조정
  if      (n % 4 == 1) setRGB(255,   0,   0);  // 빨강
  else if (n % 4 == 2) setRGB(  0, 255,   0);  // 초록
  else if (n % 4 == 3) setRGB(  0,   0, 255);  // 파랑
  else                 setRGB(  0,   0,   0);  // 꺼짐 (n%4==0)
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(255);        // [권장] 코어 버전 무관하게 0~255 통일
  lcd.init(); lcd.backlight();  // LCD I2C 초기화
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);              // 시작 시 RGB 꺼짐
  loraSetup();                  // LoRa 공통 함수 호출
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  // ===== [시험 수정 구간: 수신 처리] =====
  if (rx == "reset") {           // [수정] reset 명령어 변경 가능
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear(); lcd.setCursor(0,0); lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");  // [수정] 응답 메시지 변경 가능
  } else {
    count = rx.toInt();          // [수정] 정수 외 형식이면 파싱 방법 변경
    showCount(count);
  }
  // ===== [수정 구간 끝] =====
}

// ================================================================

*/
