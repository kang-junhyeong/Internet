// ============================================================
// CH14 / 패턴 K — 프레임 수신 후 LED/ECHO 처리 및 응답
// [키워드] LoRa, 프레임, !CMD@VAL#, 명령 처리
// [동작] 수신 → parseFrame → handleCommand → makeFrame/송신
// [배선] LoRa D5/D6 3V3/GND; 온보드 LED
// [물리적 배선 — LoRa RYLR896]
// 모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//   NC   → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [공통] LoRa_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LoRa_Common.h"
// GLOBAL: FRAME_START/SEP/END, frameCmd/Val; 주소 3개
// FUNCTION: makeFrame, parseFrame, handleCommand
// SETUP: Serial.begin; LED pinMode/초기값; loraSetup
// LOOP: 수신 → parseFrame 성공이면 handleCommand → loraSend(reply).
// [수정] J와 프레임 3문자 일치. handleCommand에 분기 추가.
// [선택/제외] 새 명령은 handleCommand 분기 추가. J와 프레임 문자 일치.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 115 // [수정] 내 주소
#define PEER_ADDRESS 116 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define FRAME_START  '!'     // [수정] 과제13 프레임 시작 (A와 같게)
#define FRAME_SEP    '@'     // [수정] 명령/값 구분
#define FRAME_END    '#'     // [수정] 프레임 끝
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";


// ===== [3. FUNCTION] =====
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// [수정] 아래 handleCommand() 에 필요한 명령을 추가·수정
String handleCommand(String cmd, String val) {
  cmd.toUpperCase();

  if (cmd == "LED") {
    // [수정] 명령 "LED", 값 "1" 또는 "ON" → 온보드 LED 켜기
    if (val == "1" || val.equalsIgnoreCase("ON"))  { digitalWrite(LED_BUILTIN, LOW);  return makeFrame("LED","ON");  }
    if (val == "0" || val.equalsIgnoreCase("OFF")) { digitalWrite(LED_BUILTIN, HIGH); return makeFrame("LED","OFF"); }
    return makeFrame("ERR","VAL");
  }
  if (cmd == "ECHO") {
    return makeFrame("ECHO", val);   // [수정] 에코: 받은 값 그대로 반환
  }
  // [추가 예시] TEMP 명령 (DHT22 필요 — 선언부에 DHT 추가 필수):
  // if (cmd == "TEMP") {
  //   float t = dht.readTemperature();
  //   if (isnan(t)) return makeFrame("ERR","DHT");
  //   return makeFrame("TEMP", String(t, 1));
  // }
  return makeFrame("ERR","CMD");     // [유지 권장] 모르는 명령 → ERR 회신
}
// ===== [수정 구간 끝] =====


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);   // [유지 권장] 시작 시 LED 꺼짐 (부논리)
  loraSetup();
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  String reply;
  if (!parseFrame(rx)) {
    Serial.println("  [프레임 오류]");
    reply = makeFrame("ERR","FRAME");
  } else {
    Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    reply = handleCommand(frameCmd, frameVal);
  }
  loraSend(PEER_ADDRESS, reply);
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MY_ADDRESS 115 // [수정] 내 주소
#define PEER_ADDRESS 116 // [수정] 상대 주소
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

// ===== [시험 수정 구간] =====
#define FRAME_START  '!'     // [수정] 과제13 프레임 시작 (A와 같게)
#define FRAME_SEP    '@'     // [수정] 명령/값 구분
#define FRAME_END    '#'     // [수정] 프레임 끝
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";

String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// [수정] 아래 handleCommand() 에 필요한 명령을 추가·수정
String handleCommand(String cmd, String val) {
  cmd.toUpperCase();

  if (cmd == "LED") {
    // [수정] 명령 "LED", 값 "1" 또는 "ON" → 온보드 LED 켜기
    if (val == "1" || val.equalsIgnoreCase("ON"))  { digitalWrite(LED_BUILTIN, LOW);  return makeFrame("LED","ON");  }
    if (val == "0" || val.equalsIgnoreCase("OFF")) { digitalWrite(LED_BUILTIN, HIGH); return makeFrame("LED","OFF"); }
    return makeFrame("ERR","VAL");
  }
  if (cmd == "ECHO") {
    return makeFrame("ECHO", val);   // [수정] 에코: 받은 값 그대로 반환
  }
  // [추가 예시] TEMP 명령 (DHT22 필요 — 선언부에 DHT 추가 필수):
  // if (cmd == "TEMP") {
  //   float t = dht.readTemperature();
  //   if (isnan(t)) return makeFrame("ERR","DHT");
  //   return makeFrame("TEMP", String(t, 1));
  // }
  return makeFrame("ERR","CMD");     // [유지 권장] 모르는 명령 → ERR 회신
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);   // [유지 권장] 시작 시 LED 꺼짐 (부논리)
  loraSetup();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  String reply;
  if (!parseFrame(rx)) {
    Serial.println("  [프레임 오류]");
    reply = makeFrame("ERR","FRAME");
  } else {
    Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    reply = handleCommand(frameCmd, frameVal);
  }
  loraSend(PEER_ADDRESS, reply);
}

*/
