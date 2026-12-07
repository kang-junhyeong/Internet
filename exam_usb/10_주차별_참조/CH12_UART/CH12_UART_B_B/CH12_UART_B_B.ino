// ============================================================
// CH12 / 패턴 B_B — B에서 A 메시지를 수신/출력
// [키워드] UART, 보드간, 수신
// [동작] Serial2 수신 → trim → 출력
// [배선] A D5→B D6, A D6←B D5, GND 공통
// [물리적 배선 — 보드 간 UART 직결]
// 보드 A(B_A.ino)와 보드 B(이 파일) 간 점퍼선 연결:
//   보드 A D5(GPIO14/TxPin) → 보드 B D6(GPIO12/RxPin)
//   보드 A D6(GPIO12/RxPin) ← 보드 B D5(GPIO14/TxPin)
//   보드 A GND              — 보드 B GND  (반드시 공통 GND)
// [공통] UART_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 보레이트/핀은 헤더 또는 #include 앞에서 변경.
// [구성] INCLUDE: "UART_Common.h"
// GLOBAL: 추가 없음 (공통 선언만 사용하거나 지역변수 사용)
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Serial2.begin(UART2_BAUD)
// LOOP: Serial2 수신 → trim → 출력 (해당 조건문과 처리 부분 복사).
// [수정] 수신 조건 안에 처리 추가. 상대 B_A.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "UART_Common.h"

// ---- B보드 (수신) ----
// Serial2.readStringUntil('\n')으로 A 메시지 수신


// ===== [2. GLOBAL] =====
// 추가 없음

// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("B보드 준비. A보드 메시지 대기...");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial2.available()) {
    String s = Serial2.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) {
      Serial.println("수신(A): " + s);
      // ===== [시험 수정 구간: 수신 처리] =====
      // 여기에 명령 처리 코드 추가
      // ===== [수정 구간 끝] =====
    }
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간: 핀/보레이트] =====
#ifndef RxPin
#define RxPin 12    // D6(GPIO12) ← 상대방 TX
#endif
#ifndef TxPin
#define TxPin 14    // D5(GPIO14) → 상대방 RX
#endif
#ifndef UART2_BAUD
#define UART2_BAUD 9600   // 보드 간 보레이트 (안정: 9600, 빠름: 115200)
#endif
// ===== [수정 구간 끝] =====

SoftwareSerial Serial2(RxPin, TxPin);

// ---- B보드 (수신) ----
// Serial2.readStringUntil('\n')으로 A 메시지 수신

void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("B보드 준비. A보드 메시지 대기...");
}

void loop() {
  if (Serial2.available()) {
    String s = Serial2.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) {
      Serial.println("수신(A): " + s);
      // ===== [시험 수정 구간: 수신 처리] =====
      // 여기에 명령 처리 코드 추가
      // ===== [수정 구간 끝] =====
    }
  }
}

*/
