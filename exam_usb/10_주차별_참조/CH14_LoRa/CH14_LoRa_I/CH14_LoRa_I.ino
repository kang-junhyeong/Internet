// ============================================================
// CH14 / 패턴 I — 터치 이벤트마다 카운트 전송, reset 입력 시 초기화
// [키워드] LoRa, 터치 카운트, reset, 전송
// [동작] 터치 에지 → 카운트 → 전송; reset 입력 → 초기화
// [배선] LoRa D5/D6 3V3/GND; 터치 OUT D4
// [물리적 배선 — LoRa RYLR896]
// 모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//   NC   → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [물리적 배선 — 터치센서 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC → 3.3V
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
// [공통] LoRa_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LoRa_Common.h"
// GLOBAL: TOUCH_PIN, count, lastTouch; 주소 3개
// FUNCTION: 추가 없음
// SETUP: Serial.begin; pinMode(TOUCH_PIN,INPUT); loraSetup
// LOOP: 터치 에지 조건에서 count++/송신; 시리얼 reset 분기; 응답 수신.
// [수정] 1184→1183; 기존 분리본은 뗄 때 카운트, 누를 때는 nowTouch && !lastTouch. reset 방향은 문제 지시. 상대 H.
// [선택/제외] 누르는 순간과 떼는 순간의 조건 구분. 상대 H.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 1184 // [수정] 내 주소
#define PEER_ADDRESS 1183 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"


// ===== [2. GLOBAL] =====
#define TOUCH_PIN 2         // D4(GPIO2). [수정] 다른 핀으로 변경 시 GPIO 번호 사용
// ===== [수정 구간 끝] =====

int count = 0;
bool lastTouch = false;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);   // 터치센서 자체 출력 → INPUT (INPUT_PULLUP 아님)
  loraSetup();                 // LoRa 공통 함수 호출
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}


// ===== [5. LOOP] =====
void loop() {
  // 터치 상승 엣지 감지 (뗄 때 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);  // 터치 시 LOW (센서 사양 확인)
  // ===== [시험 수정 구간: 터치 감지 조건] =====
  if (!nowTouch && lastTouch) {   // [수정] 뗄 때 카운트. "누를 때"면: if (nowTouch && !lastTouch)
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  // ===== [수정 구간 끝] =====
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: reset 명령] =====
    if (cmd == "reset") {        // [수정] reset 명령어 변경 가능. 패턴 H 의 rx == "reset" 과 일치시킬 것
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
    // ===== [수정 구간 끝] =====
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);   // 터치 디바운스 최소화. 인터럽트 방식으로 대체 시 제거 가능
}

// ================================================================

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MY_ADDRESS 1184 // [수정] 내 주소
#define PEER_ADDRESS 1183 // [수정] 상대 주소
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

#define TOUCH_PIN 2         // D4(GPIO2). [수정] 다른 핀으로 변경 시 GPIO 번호 사용
// ===== [수정 구간 끝] =====

int count = 0;
bool lastTouch = false;

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);   // 터치센서 자체 출력 → INPUT (INPUT_PULLUP 아님)
  loraSetup();                 // LoRa 공통 함수 호출
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}

void loop() {
  // 터치 상승 엣지 감지 (뗄 때 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);  // 터치 시 LOW (센서 사양 확인)
  // ===== [시험 수정 구간: 터치 감지 조건] =====
  if (!nowTouch && lastTouch) {   // [수정] 뗄 때 카운트. "누를 때"면: if (nowTouch && !lastTouch)
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  // ===== [수정 구간 끝] =====
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: reset 명령] =====
    if (cmd == "reset") {        // [수정] reset 명령어 변경 가능. 패턴 H 의 rx == "reset" 과 일치시킬 것
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
    // ===== [수정 구간 끝] =====
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);   // 터치 디바운스 최소화. 인터럽트 방식으로 대체 시 제거 가능
}

// ================================================================

*/
