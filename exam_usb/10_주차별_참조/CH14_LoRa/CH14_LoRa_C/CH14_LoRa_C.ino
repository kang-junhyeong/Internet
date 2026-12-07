// ============================================================
// CH14 / 패턴 C — 수신 원문과 payload를 모니터에 표시
// [키워드] LoRa, 단방향 수신, 출력
// [동작] 수신 → +RCV 확인 → 필드 분리 → 출력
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
// GLOBAL: 주소 3개; 수신 문자열은 Common에 있음
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); loraSetup();
// LOOP: if (Serial2.available()) 안에서 +RCV= 확인 후 rxData 추출/출력.
// [수정] 콤마 포함 데이터면 공통 loraReceive()로 loop 교체; LCD는 수신 조건 안에 출력. 상대 B.
// [선택/제외] 일반 수신은 String rx=loraReceive(); if(rx.length()>0) { Serial.println(rx); } 로 교체 가능.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 116 // [수정] 내 주소
#define PEER_ADDRESS 115 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // ===== [시험 수정 구간: 수신 처리] =====
      // [수정] 아래 Serial.println을 lcd.print 등으로 교체
      rxData.trim();   // [권장] 개행 문자 제거 — trim() 없으면 비교 오류 가능
      Serial.println("송신자 주소 : " + TxAddress);
      Serial.println("Rx Data (Payload) : " + rxData);
      // [추가 예시] 조건별 처리: if (rxData.startsWith("TEMP:")) { ... }
      // ===== [수정 구간 끝] =====
      Serial.println("----------------------------");
    }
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

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
}

void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // ===== [시험 수정 구간: 수신 처리] =====
      // [수정] 아래 Serial.println을 lcd.print 등으로 교체
      rxData.trim();   // [권장] 개행 문자 제거 — trim() 없으면 비교 오류 가능
      Serial.println("송신자 주소 : " + TxAddress);
      Serial.println("Rx Data (Payload) : " + rxData);
      // [추가 예시] 조건별 처리: if (rxData.startsWith("TEMP:")) { ... }
      // ===== [수정 구간 끝] =====
      Serial.println("----------------------------");
    }
  }
}

// ================================================================

*/
