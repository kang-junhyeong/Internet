// ============================================================
// CH14 / 패턴 F — A가 식 전송 후 결과/오류 표시
// [키워드] LoRa, 계산기, 수식 입력
// [동작] 수신 처리 → 입력/전송 → 시간초과 확인
// [배선] LoRa VDD 3V3 GND GND TXD D6 RXD D5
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
// GLOBAL: lastExpr, waiting, sendTime, REPLY_TIMEOUT; 주소 3개
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); loraSetup();
// LOOP: RES/ERR 수신 처리 → 식 입력/송신 → waiting 시간초과 확인.
// [수정] 응답 대기 시간/표시 형식 변경. 상대 G.
// [선택/제외] LCD는 RES= 성공 분기 내부에 추가. B의 G와 응답 형식 일치.
// [!] 엔드노드 LCD에 결과 표시가 필요하면 F 대신 N_A, G 대신 N_B 사용.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 116 // [수정] 내 주소
#define PEER_ADDRESS 115 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"


// ===== [2. GLOBAL] =====
const unsigned long REPLY_TIMEOUT = 3000;  // [수정] 응답 대기 시간(ms). 기본 3초.
// ===== [수정 구간 끝] =====

String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    // ===== [시험 수정 구간: 응답 파싱] =====
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
    // [수정 예시] 프레임 "@RES#결과!":
    //   if (rx.startsWith("@RES#")) {
    //     String res = rx.substring(rx.indexOf('#')+1, rx.length()-1);
    //     Serial.println("결과: " + lastExpr + " = " + res);
    //   }
    // ===== [수정 구간 끝] =====
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음 (" + String(REPLY_TIMEOUT) + "ms)");
  }
}

// ================================================================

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

const unsigned long REPLY_TIMEOUT = 3000;  // [수정] 응답 대기 시간(ms). 기본 3초.
// ===== [수정 구간 끝] =====

String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    // ===== [시험 수정 구간: 응답 파싱] =====
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
    // [수정 예시] 프레임 "@RES#결과!":
    //   if (rx.startsWith("@RES#")) {
    //     String res = rx.substring(rx.indexOf('#')+1, rx.length()-1);
    //     Serial.println("결과: " + lastExpr + " = " + res);
    //   }
    // ===== [수정 구간 끝] =====
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음 (" + String(REPLY_TIMEOUT) + "ms)");
  }
}

// ================================================================

*/
