// ============================================================
// CH14 / 패턴 N_A — 게이트웨이: 계산식 LoRa 전송
// [키워드] LoRa, 계산기, 수식 전송, LCD 출력 없음
// [동작] 시리얼 모니터 입력 → LoRa 전송 (엔드노드 N_B가 계산 후 LCD 표시)
// [용도 구분]
//   계산 결과를 게이트웨이 시리얼 출력 → F + G 사용
//   계산 결과를 엔드노드 LCD 표시 → N_A + N_B 사용  ← 이 패턴
//   양쪽 출력 → N_A + N_B (ENABLE_REPLY=1)
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [공통] LoRa_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기.
// [구성] INCLUDE: "LoRa_Common.h"
// GLOBAL: 주소 3개
// FUNCTION: 없음
// SETUP: Serial.begin(115200); loraSetup();
// LOOP: 시리얼 입력 → trim → loraSend(PEER_ADDRESS, expr)
// [수정] 주소, NETWORK_ID. 상대 N_B.
// [선택/제외] ENABLE_REPLY=1인 N_B와 쌍을 이루면 응답 수신 분기 추가 가능.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지.
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS   116  // [수정] 게이트웨이 주소
#define PEER_ADDRESS 115  // [수정] 엔드노드 주소
#define NETWORK_ID   6    // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"

// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 없음


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, 7/2, -3*-2, 8/0)");
  Serial.println("엔드노드 LCD에 결과 표시. 상대: N_B (주소 " + String(PEER_ADDRESS) + ")");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    // ===== [시험 수정 구간: 입력 처리] =====
    expr.trim();
    if (expr.length() > 0) {
      loraSend(PEER_ADDRESS, expr);
    }
    // ===== [수정 구간 끝] =====
  }

  // ENABLE_REPLY=1인 N_B와 쌍을 이루면 아래 주석 해제
  // String rx = loraReceive();
  // if (rx.length() > 0) Serial.println("[응답] " + rx);
}

// ================================================================

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116  // [수정] 게이트웨이 주소
#define PEER_ADDRESS 115  // [수정] 엔드노드 주소
#define NETWORK_ID   6    // [수정] 두 보드 동일
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) { char c = Serial2.read(); response += c; }
  }
  if (debug) Serial.print(response);
  return response;
}

void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                     300, DEBUG);
  sendData("AT+RESET\r\n",              300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n",     300, DEBUG);
  sendData("AT+ADDRESS="   + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID)  + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, 7/2, -3*-2, 8/0)");
}

void loop() {
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    // ===== [시험 수정 구간] =====
    expr.trim();
    if (expr.length() > 0) loraSend(PEER_ADDRESS, expr);
    // ===== [수정 구간 끝] =====
  }
}
*/
