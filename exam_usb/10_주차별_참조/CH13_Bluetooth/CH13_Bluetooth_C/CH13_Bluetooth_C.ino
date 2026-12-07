// ============================================================
// CH13 / 패턴 C — USB에서 HC-06 AT 명령 직접 입력
// [키워드] Bluetooth, AT, HC-06 설정
// [동작] Serial 입력 → Serial3 전송 → 응답 출력
// [배선] HC-06 TXD D6 RXD D7 GND 공통, 모듈 전원 확인
// [물리적 배선 — HC-06 Bluetooth 모듈]
// 모듈 기판 핀 레이블 기준:
//   VCC → 3.3V (또는 5V, 모듈 사양 확인)
//   GND → GND
//   TXD → D6(GPIO12)  ← NodeMCU RxPin (교차 연결)
//   RXD → D7(GPIO13)  → NodeMCU TxPin (교차 연결)
// [주의] LoRa D6과 충돌; 시험에서 LoRa 사용 시 BT 미연결
// [공통] Bluetooth_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "Bluetooth_Common.h"
// GLOBAL: RxPin, TxPin, BT_BAUD
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Serial3.begin(BT_BAUD)
// LOOP: Serial 입력 → Serial3 전송 → 응답 출력 (해당 조건문과 처리 부분 복사).
// [수정] 현재 baud에 맞춤; 연결 해제 상태, No line ending. 펌웨어별 명령 확인.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define RxPin 12 // [수정] D6
#define TxPin 13 // [수정] D7

// ===== [1. INCLUDE] =====
#include "Bluetooth_Common.h"


// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define BT_BAUD 38400    // 현재 HC-06 설정 속도에 맞출 것 (기본 9600)
// ===== [수정 구간 끝] =====



// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  Serial.println("HC-06 AT 터미널. 줄끝: No line ending");
  Serial.println("예) AT  AT+NAME=NODEMCU  AT+BAUD6");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial3.available()) {           // HC-06 → 모니터
    Serial.write(Serial3.read());
  }
  if (Serial.available()) {            // 모니터 → HC-06
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial3.print(cmd);
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define RxPin 12 // [수정] D6
#define TxPin 13 // [수정] D7
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SoftwareSerial.h>
#ifndef RxPin
#define RxPin 12 // D6
#endif
#ifndef TxPin
#define TxPin 13 // D7
#endif
SoftwareSerial Serial3(RxPin, TxPin);


// ===== [시험 수정 구간] =====
#define BT_BAUD 38400    // 현재 HC-06 설정 속도에 맞출 것 (기본 9600)
// ===== [수정 구간 끝] =====


void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  Serial.println("HC-06 AT 터미널. 줄끝: No line ending");
  Serial.println("예) AT  AT+NAME=NODEMCU  AT+BAUD6");
}

void loop() {
  if (Serial3.available()) {           // HC-06 → 모니터
    Serial.write(Serial3.read());
  }
  if (Serial.available()) {            // 모니터 → HC-06
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial3.print(cmd);
  }
}

*/
