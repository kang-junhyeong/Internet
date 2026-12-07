// CH14_LoRa_H.ino — [패턴 H: 과제14 엔드노드 1183 (LCD+RGB+reset)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 카운트 전송 측에 CH14_LoRa_I.ino (패턴 I, 주소 1184) 업로드
// 시리얼: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈, LCD I2C(0x27, 16x2), RGB LED(캐소드공통)
// 라이브러리: SoftwareSerial (공통), Wire, LiquidCrystal_I2C
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//     LCD SCL=D1(GPIO5), SDA=D2(GPIO4)
//     RGB R=D7(GPIO13), G=D8(GPIO15), B=D3(GPIO0)
//
// 원본: CH14_LoRa.ino 패턴 H
// 수정할 곳: [시험 수정 구간] 검색 — MY_ADDRESS, PEER_ADDRESS, RGB 핀, 색 매핑
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [주의] RGB 핀 D8(GPIO15) 부팅시 LOW, D3(GPIO0) 부팅시 HIGH
//        LCD I2C D1/D2와 RGB D1/D2 충돌 → D7/D8/D3 사용 (기본 RGB 핀인 D1/D2/D3 대신)
//        analogWriteRange: setup에 analogWriteRange(255) 추가 권장
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 INCLUDE]  #include <Wire.h>, #include <LiquidCrystal_I2C.h>
// [추가 GLOBAL]   PIN_R/G/B, LiquidCrystal_I2C lcd, int count
// [추가 FUNCTION] setRGB(), showCount()

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
// MY_ADDRESS / PEER_ADDRESS / NETWORK_ID 는 LoRa_Common.ino 의 [시험 수정 구간] 에서 수정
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
  loraSetup();                  // LoRa_Common.ino 의 함수 호출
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
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_H_STANDALONE.ino — 패턴 H 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896, LCD I2C, RGB LED
// 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD, SCL=D1, SDA=D2, R=D7, G=D8, B=D3

#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1183
#define PEER_ADDRESS 1184
#define NETWORK_ID   6
#define PIN_R 13
#define PIN_G 15
#define PIN_B 0
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);
int count = 0;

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

void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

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

void setRGB(int r, int g, int b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showCount(int n) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Count: " + String(n));
  // ===== [시험 수정 구간: 색 매핑] =====
  if      (n % 4 == 1) setRGB(255,   0,   0);
  else if (n % 4 == 2) setRGB(  0, 255,   0);
  else if (n % 4 == 3) setRGB(  0,   0, 255);
  else                 setRGB(  0,   0,   0);
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(255);
  lcd.init(); lcd.backlight();
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  setRGB(0, 0, 0);
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("수신: " + rx);
  // ===== [시험 수정 구간: 수신 처리] =====
  if (rx == "reset") {
    count = 0;
    setRGB(0, 0, 0);
    lcd.clear(); lcd.setCursor(0,0); lcd.print("Reset!");
    loraSend(PEER_ADDRESS, "reset_ok");
  } else {
    count = rx.toInt();
    showCount(count);
  }
  // ===== [수정 구간 끝] =====
}
*/
