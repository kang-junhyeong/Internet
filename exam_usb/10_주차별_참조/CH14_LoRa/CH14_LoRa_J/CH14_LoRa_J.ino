// ============================================================
// CH14 / 패턴 J — LED 1을 프레임으로 변환해 전송하고 응답 파싱
// [키워드] LoRa, 프레임, @CMD#VAL!, 명령 전송
// [동작] 입력 → makeFrame → 전송 → parseFrame → 출력
// [배선] LoRa D5/D6 3V3/GND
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
// GLOBAL: FRAME_START/SEP/END, frameCmd/Val, sendTime, waiting, timeout
// FUNCTION: makeFrame, parseFrame
// SETUP: Serial.begin; loraSetup
// LOOP: 모니터 입력 → makeFrame → 송신; 수신 → parseFrame; timeout.
// [수정] K와 프레임 시작/구분/종료 문자를 동일하게 변경. 현재 J/K 기본값 다름.
// [선택/제외] J/K는 시작/구분/종료 문자를 일치시켜야 함.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 116 // [수정] 내 주소
#define PEER_ADDRESS 115 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define FRAME_START  '@'     // [수정] 프레임 시작 문자 (B와 같게)
#define FRAME_SEP    '#'     // [수정] 명령/값 구분 문자
#define FRAME_END    '!'     // [수정] 프레임 끝 문자
const unsigned long RESP_TIMEOUT = 3000;   // [수정] 응답 대기 시간 (ms)
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";
unsigned long sendTime = 0;
bool waiting = false;

// 참고: 명령과 값으로 프레임 만들기: makeFrame("LED","1") → "@LED#1!"

// ===== [3. FUNCTION] =====
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 참고: 프레임 검사 + 분해 (B와 같은 규칙). 올바르면 true, frameCmd/frameVal 채움
bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;                     // 최소 "@A#1!"
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("입력: LED 1 / PWM 512 / ECHO hi / 또는 @LED#1! 그대로");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      int sp = line.indexOf(' ');
      String out = line;
      // [수정] 공백 구분 입력을 자동으로 프레임으로 변환 ("LED 1" → "@LED#1!")
      if (line.charAt(0) != FRAME_START && sp > 0) {
        String v = line.substring(sp + 1);
        v.trim();
        out = makeFrame(line.substring(0, sp), v);
      }
      sendTime = millis(); waiting = true;
      loraSend(PEER_ADDRESS, out);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (parseFrame(rx)) {
      if (frameCmd == "ERR") Serial.println("  [B 오류] " + frameVal);
      else Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    }
  }
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MY_ADDRESS 116 // [수정] 내 주소
#define PEER_ADDRESS 115 // [수정] 상대 주소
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
#define FRAME_START  '@'     // [수정] 프레임 시작 문자 (B와 같게)
#define FRAME_SEP    '#'     // [수정] 명령/값 구분 문자
#define FRAME_END    '!'     // [수정] 프레임 끝 문자
const unsigned long RESP_TIMEOUT = 3000;   // [수정] 응답 대기 시간 (ms)
// ===== [수정 구간 끝] =====

String frameCmd = "";
String frameVal = "";
unsigned long sendTime = 0;
bool waiting = false;

// 참고: 명령과 값으로 프레임 만들기: makeFrame("LED","1") → "@LED#1!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 참고: 프레임 검사 + 분해 (B와 같은 규칙). 올바르면 true, frameCmd/frameVal 채움
bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;                     // 최소 "@A#1!"
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("입력: LED 1 / PWM 512 / ECHO hi / 또는 @LED#1! 그대로");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      int sp = line.indexOf(' ');
      String out = line;
      // [수정] 공백 구분 입력을 자동으로 프레임으로 변환 ("LED 1" → "@LED#1!")
      if (line.charAt(0) != FRAME_START && sp > 0) {
        String v = line.substring(sp + 1);
        v.trim();
        out = makeFrame(line.substring(0, sp), v);
      }
      sendTime = millis(); waiting = true;
      loraSend(PEER_ADDRESS, out);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (parseFrame(rx)) {
      if (frameCmd == "ERR") Serial.println("  [B 오류] " + frameVal);
      else Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    }
  }
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}

*/
