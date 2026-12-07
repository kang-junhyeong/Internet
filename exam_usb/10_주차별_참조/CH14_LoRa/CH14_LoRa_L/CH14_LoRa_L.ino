// ============================================================
// CH14 / 패턴 L — 인터럽트마다 카운트를 상대에 전송
// [키워드] LoRa, 하드웨어 인터럽트, 카운트
// [동작] ISR 카운트/플래그 → loop 송신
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
// GLOBAL: INT_PIN, INT_MODE, DEBOUNCE_MS, volatile intCount/intFlag/lastIntTime
// FUNCTION: intOccur
// SETUP: Serial.begin; loraSetup; pinMode; attachInterrupt
// LOOP: if(intFlag) 안에서 카운트 복사/전송. ISR은 카운트·플래그만.
// [수정] 에지, 디바운스, 메시지 수정. 수신 C 또는 표시 H 활용(형식 일치).
// [선택/제외] 인터럽트 안에서는 LoRa/Serial/LCD 출력 금지.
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
#define INT_PIN      D4      // [수정] 인터럽트 핀. D4=GPIO2. PIR이면 같은 핀 사용 가능
#define INT_MODE     FALLING // [수정] FALLING(터치 순간) / RISING(PIR, 뗄 때) / CHANGE
const unsigned long DEBOUNCE_MS = 200;   // [수정] 채터링 방지 최소 시간(ms)
// ===== [수정 구간 끝] =====

volatile int intCount = 0;              // [필수] ISR과 loop 공유 → volatile 필수
volatile boolean intFlag = false;       // [필수] ISR → loop 알림 플래그
volatile unsigned long lastIntTime = 0; // [필수] 디바운스용 타임스탬프

// [필수] ISR: IRAM_ATTR 필수. ISR 안에서 Serial·delay·LoRa 송신 금지.

// ===== [3. FUNCTION] =====
void IRAM_ATTR intOccur() {
  unsigned long now = millis();
  if (now - lastIntTime < DEBOUNCE_MS) return;  // 채터링 무시
  lastIntTime = now;
  intCount++;
  intFlag = true;   // loop 에 알림
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(INT_PIN, INPUT);   // [수정] 버튼(→GND)이면 INPUT_PULLUP
  attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);
}


// ===== [5. LOOP] =====
void loop() {
  if (intFlag) {
    intFlag = false;           // 플래그 먼저 내리기 (새 인터럽트 놓치지 않음)
    int count = intCount;      // volatile 변수 복사
    Serial.println("[인터럽트] " + String(count) + "회");
    loraSend(PEER_ADDRESS, String(count));   // [수정] 메시지 형식 변경 가능
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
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
#define INT_PIN      D4      // [수정] 인터럽트 핀. D4=GPIO2. PIR이면 같은 핀 사용 가능
#define INT_MODE     FALLING // [수정] FALLING(터치 순간) / RISING(PIR, 뗄 때) / CHANGE
const unsigned long DEBOUNCE_MS = 200;   // [수정] 채터링 방지 최소 시간(ms)
// ===== [수정 구간 끝] =====

volatile int intCount = 0;              // [필수] ISR과 loop 공유 → volatile 필수
volatile boolean intFlag = false;       // [필수] ISR → loop 알림 플래그
volatile unsigned long lastIntTime = 0; // [필수] 디바운스용 타임스탬프

// [필수] ISR: IRAM_ATTR 필수. ISR 안에서 Serial·delay·LoRa 송신 금지.
void IRAM_ATTR intOccur() {
  unsigned long now = millis();
  if (now - lastIntTime < DEBOUNCE_MS) return;  // 채터링 무시
  lastIntTime = now;
  intCount++;
  intFlag = true;   // loop 에 알림
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(INT_PIN, INPUT);   // [수정] 버튼(→GND)이면 INPUT_PULLUP
  attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);
}

void loop() {
  if (intFlag) {
    intFlag = false;           // 플래그 먼저 내리기 (새 인터럽트 놓치지 않음)
    int count = intCount;      // volatile 변수 복사
    Serial.println("[인터럽트] " + String(count) + "회");
    loraSend(PEER_ADDRESS, String(count));   // [수정] 메시지 형식 변경 가능
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}

*/
