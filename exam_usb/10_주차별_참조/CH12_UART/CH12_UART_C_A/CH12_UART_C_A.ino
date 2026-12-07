// ============================================================
// CH12 / 패턴 C_A — A가 식을 보내고 결과 수신
// [키워드] UART, 계산기, 식 전송
// [동작] 입력 → 전송 → RES/ERR 출력
// [배선] A D5→B D6, A D6←B D5, GND 공통
// [물리적 배선 — 보드 간 UART 직결]
// 보드 A(이 파일)와 보드 B(C_B.ino) 간 점퍼선 연결:
//   보드 A D5(GPIO14/TxPin) → 보드 B D6(GPIO12/RxPin)
//   보드 A D6(GPIO12/RxPin) ← 보드 B D5(GPIO14/TxPin)
//   보드 A GND              — 보드 B GND  (반드시 공통 GND)
// [공통] UART_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 보레이트/핀은 헤더 또는 #include 앞에서 변경.
// [구성] INCLUDE: "UART_Common.h"
// GLOBAL: 추가 없음 (공통 선언만 사용하거나 지역변수 사용)
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); Serial2.begin(UART2_BAUD)
// LOOP: 입력 → 전송 → RES/ERR 출력 (해당 조건문과 처리 부분 복사).
// [수정] 상대 C_B; 프레임 형식 일치.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "UART_Common.h"


// ===== [2. GLOBAL] =====
// 추가 없음

// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2, 7-1):");
}

// ===== [5. LOOP] =====
void loop() {
  // 모니터 입력 → B보드로 전송
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      Serial2.print(expr + "\r\n");
      Serial.println("전송: " + expr);
    }
  }
  // B보드 결과 수신
  if (Serial2.available()) {
    String res = Serial2.readStringUntil('\n');
    res.trim();
    if (res.length() > 0) {
      Serial.println("결과: " + res);
      if (res.startsWith("RES=")) Serial.println("= " + res.substring(4));
      else if (res.startsWith("ERR=")) Serial.println("오류: " + res.substring(4));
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

void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2, 7-1):");
}
void loop() {
  // 모니터 입력 → B보드로 전송
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      Serial2.print(expr + "\r\n");
      Serial.println("전송: " + expr);
    }
  }
  // B보드 결과 수신
  if (Serial2.available()) {
    String res = Serial2.readStringUntil('\n');
    res.trim();
    if (res.length() > 0) {
      Serial.println("결과: " + res);
      if (res.startsWith("RES=")) Serial.println("= " + res.substring(4));
      else if (res.startsWith("ERR=")) Serial.println("오류: " + res.substring(4));
    }
  }
}


*/
