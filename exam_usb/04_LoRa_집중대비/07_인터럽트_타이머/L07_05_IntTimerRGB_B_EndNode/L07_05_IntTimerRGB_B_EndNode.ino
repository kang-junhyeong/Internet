/*
 * ==================================================================
 * 코드명   : L07_05_IntTimerRGB_B_EndNode
 * 분류     : [자체] 보충/응용 (과제 10주 로직을 LoRa로 분리 — 교재 실험 9-5 Ticker 100ms 구조 응용)
 * 구현 기능: 게이트웨이(116)의 "@RGB#START!" 수신 → 0.2초 Ticker 시작, 인터럽트 5회(=1초)마다
 *            RGB 색 변경 RED → GREEN → BLUE → 꺼짐 → RED ...  ("@RGB#STOP!" → 즉시 꺼짐, Ticker 해제)
 *            색이 바뀔 때마다 "@COLOR#색이름!" 으로 게이트웨이에 보고 (REPORT_COLOR)
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 과제 10주 + 13주
 * 출처     : survey/TASKS.md 10.png, original_code/CH09/CH09-05_RGBTicker100ms_book.txt
 *            (colorChange ISR, intCount, colorSelect, RGBLED_Display — 교수님 이름 유지)
 * 준비 부품: NodeMCU 1, RYLR896 1, 3색 RGB LED(캐소드 공통) 1, 220Ω 3
 * 라이브러리: SoftwareSerial, Ticker (코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND (교재 그림 9.7)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (상대 보드 A에서 터치 유지 후 뗌)
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *   [송신] @RGB#START!                     [수신] @RGB#START! (RSSI -40)
 *                                         색 순환 시작 → RED
 *   [수신] @ACK#START!                     [송신] @ACK#START!
 *   [수신] @COLOR#GREEN!                   색 변경 → GREEN / [송신] @COLOR#GREEN!
 *   [수신] @COLOR#BLUE!                    색 변경 → BLUE  / [송신] @COLOR#BLUE!
 *   [수신] @COLOR#OFF!                     색 변경 → OFF   / [송신] @COLOR#OFF!
 *   [송신] @RGB#STOP!                      [수신] @RGB#STOP! → 정지, LED 꺼짐
 *   [수신] @ACK#STOP!                      [송신] @ACK#STOP!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 타이머 주기(TICK_MS)·색 변경 횟수(TICKS_PER_COLOR), 시작색
 * 원본 대비: 교재 실험 9-5는 0.1초×10회 → 과제 10주 요구대로 0.2초×5회. 시작/정지를 LoRa 명령으로.
 *            과제에 "터치 시작 시 바로 RED인지 1초 뒤인지" 미지정 → 여기서는 바로 RED (START_COLOR로 변경 가능)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const int rLedPin = 5;       // D1 빨강 (교재)
const int gLedPin = 4;       // D2 초록
const int bLedPin = 0;       // D3 파랑
const int TICK_MS = 200;           // 타이머 인터럽트 주기 0.2초 (과제 10주 빨간 글씨)
const int TICKS_PER_COLOR = 5;     // 0.2초 × 5 = 1초마다 색 변경
const int START_COLOR = 1;         // 시작 색 (1=RED 바로 켜기, 0=꺼진 상태에서 1초 뒤 RED)
#define REPORT_COLOR true          // 색 바뀔 때 게이트웨이에 @COLOR 보고

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <Ticker.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";
Ticker timer2;                       // Ticker 객체 (교재 이름)
volatile int colorSelect = 0;        // 색 선택 (0:끄기, 1:빨강, 2:초록, 3:파랑)
volatile int intCount = 0;           // 타이머 인터럽트 발생 횟수
volatile boolean colorFlag = false;  // 색이 바뀜 → loop에서 표시·보고
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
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
  if (debug) {
    Serial.print(response);
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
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

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// 타이머 인터럽트 서비스 루틴 (교재 colorChange) — 0.2초마다, 5회째 색 변경
void IRAM_ATTR colorChange() {
  intCount++;
  if (intCount == TICKS_PER_COLOR) {   // 1초 도달
    colorSelect++;                     // RED→GREEN→BLUE→끄기→RED
    if (colorSelect == 4) colorSelect = 0;
    intCount = 0;
    colorFlag = true;
  }
}

// 교수님 원본 함수: 번호에 따라 RGB LED 색 출력 (0:끄기, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
      break;
    case 1 :
      digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
      break;
    case 2 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);
      break;
    case 3 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, HIGH);
      break;
  }
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);                   // 시작 시 꺼짐
  Serial.println("게이트웨이 @RGB#START! / @RGB#STOP! 대기 중...");
}

void loop() {
  // 1) 색 변경 처리 (ISR이 세운 플래그)
  if (colorFlag) {
    colorFlag = false;
    int c = colorSelect;
    RGBLED_Display(c);
    Serial.println("색 변경 → " + colorName[c]);
    if (REPORT_COLOR) loraSend(PEER_ADDRESS, makeFrame("COLOR", colorName[c]));
  }

  // 2) 게이트웨이 명령
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) return;

  // ===== [시험 수정 구간: 명령 처리] =====
  if (frameCmd == "RGB" && frameVal == "START") {
    timer2.detach();
    noInterrupts();
    colorSelect = START_COLOR;         // 바로 RED
    intCount = 0;
    colorFlag = false;
    interrupts();
    RGBLED_Display(colorSelect);
    timer2.attach_ms(TICK_MS, colorChange);   // 0.2초 타이머 시작
    Serial.println("색 순환 시작 → " + colorName[colorSelect]);
    loraSend(PEER_ADDRESS, makeFrame("ACK", "START"));
  } else if (frameCmd == "RGB" && frameVal == "STOP") {
    timer2.detach();                   // 타이머 해제
    colorSelect = 0;
    colorFlag = false;
    RGBLED_Display(0);                 // 떼면 바로 꺼짐
    Serial.println("정지, LED 꺼짐");
    loraSend(PEER_ADDRESS, makeFrame("ACK", "STOP"));
  }
  // ===== [명령 처리 끝] =====
}
