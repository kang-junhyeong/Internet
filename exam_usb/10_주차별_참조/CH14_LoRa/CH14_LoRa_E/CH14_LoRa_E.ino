// ============================================================
// CH14 / 패턴 E — A에서 명령을 보내고 B의 응답 출력
// [키워드] LoRa, 시리얼 입력, 양방향, 명령 전송
// [동작] 모니터 입력 → 송신 → 수신 → 출력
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
// GLOBAL: 주소 3개; 추가 변수 없음
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); loraSetup();
// LOOP: 입력 while(Serial.available())는 송신; if(rx.length()>0)는 수신 처리.
// [수정] 송신만이면 수신 블록 제외; 수신만이면 입력 블록 제외; LCD 출력은 수신 조건 안. 상대 D.
// [선택/제외] 송신만이면 수신 블록 제외. 수신만이면 입력 while 블록 제외.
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
  Serial.println("명령 입력 (예: DHT / LED ON / LED OFF)");
  Serial.println("모니터 줄끝: 새 줄");
}


// ===== [5. LOOP] =====
void loop() {
  // 모니터 → 엔드노드 전송
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();     // [유지 권장] 개행·공백 제거
    if (command.length() == 0) continue;
    Serial.println(command);
    // ===== [시험 수정 구간: 전송] =====
    loraSend(PEER_ADDRESS, command);  // [수정] 명령어 가공 필요 시 여기서 변환
    // ===== [수정 구간 끝] =====
  }
  // 엔드노드 → 수신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    // ===== [시험 수정 구간: 수신 처리] =====
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    // [추가 예시] RSSI 출력: Serial.println("RSSI: " + String(rxRSSI));
    // [추가 예시] LCD 출력: lcd.clear(); lcd.setCursor(0,0); lcd.print(rx.substring(0,16));
    Serial.println("----------------------------");
    // ===== [수정 구간 끝] =====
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
  Serial.println("명령 입력 (예: DHT / LED ON / LED OFF)");
  Serial.println("모니터 줄끝: 새 줄");
}

void loop() {
  // 모니터 → 엔드노드 전송
  while (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();     // [유지 권장] 개행·공백 제거
    if (command.length() == 0) continue;
    Serial.println(command);
    // ===== [시험 수정 구간: 전송] =====
    loraSend(PEER_ADDRESS, command);  // [수정] 명령어 가공 필요 시 여기서 변환
    // ===== [수정 구간 끝] =====
  }
  // 엔드노드 → 수신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    // ===== [시험 수정 구간: 수신 처리] =====
    Serial.println("----------------------------");
    Serial.println("Rx Data (Payload) : " + rx);
    // [추가 예시] RSSI 출력: Serial.println("RSSI: " + String(rxRSSI));
    // [추가 예시] LCD 출력: lcd.clear(); lcd.setCursor(0,0); lcd.print(rx.substring(0,16));
    Serial.println("----------------------------");
    // ===== [수정 구간 끝] =====
  }
}

// ================================================================

*/
