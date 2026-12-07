// ============================================================
// CH12 / 패턴 C_B — B에서 식을 계산하여 회신
// [키워드] UART, 계산기, 계산 회신
// [동작] 수신 → calculate → RES/ERR 회신
// [배선] A D5→B D6, A D6←B D5, GND 공통
// [물리적 배선 — 보드 간 UART 직결]
// 보드 A(C_A.ino)와 보드 B(이 파일) 간 점퍼선 연결:
//   보드 A D5(GPIO14/TxPin) → 보드 B D6(GPIO12/RxPin)
//   보드 A D6(GPIO12/RxPin) ← 보드 B D5(GPIO14/TxPin)
//   보드 A GND              — 보드 B GND  (반드시 공통 GND)
// [공통] UART_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 보레이트/핀은 헤더 또는 #include 앞에서 변경.
// [구성] INCLUDE: "UART_Common.h"
// GLOBAL: calcError
// FUNCTION: isOp, findOperator, calculate
// SETUP: Serial.begin(115200); Serial2.begin(UART2_BAUD)
// LOOP: 수신 → calculate → RES/ERR 회신 (해당 조건문과 처리 부분 복사).
// [수정] 연산 함수 및 응답 형식 수정; 상대 C_A.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "UART_Common.h"

// ----- 계산기 함수 (여기부터 복사) -----

// ===== [2. GLOBAL] =====
String calcError = "";


// ===== [3. FUNCTION] =====
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  double a = left.toDouble(), b = right.toDouble(), r = 0;
  if (op == '+')      r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  return (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
}
// ----- 계산기 함수 끝 -----

// ---- B보드 (계산, 결과 회신) ----

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("계산 B보드 대기 중...");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial2.available()) {
    String expr = Serial2.readStringUntil('\n');
    expr.trim();
    if (expr.length() == 0) return;
    Serial.println("수신 식: " + expr);

    // ===== [시험 수정 구간: 계산 로직] =====
    String result = calculate(expr);
    String reply  = (calcError == "") ? "RES=" + result : "ERR=" + calcError;
    // ===== [수정 구간 끝] =====

    if (calcError == "") Serial.println("계산: " + expr + " = " + result);
    else Serial.println("오류: " + calcError);

    Serial2.print(reply + "\r\n");
    Serial.println("회신: " + reply);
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

// ----- 계산기 함수 (여기부터 복사) -----
String calcError = "";

bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  double a = left.toDouble(), b = right.toDouble(), r = 0;
  if (op == '+')      r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  return (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
}
// ----- 계산기 함수 끝 -----

// ---- B보드 (계산, 결과 회신) ----
void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("계산 B보드 대기 중...");
}

void loop() {
  if (Serial2.available()) {
    String expr = Serial2.readStringUntil('\n');
    expr.trim();
    if (expr.length() == 0) return;
    Serial.println("수신 식: " + expr);

    // ===== [시험 수정 구간: 계산 로직] =====
    String result = calculate(expr);
    String reply  = (calcError == "") ? "RES=" + result : "ERR=" + calcError;
    // ===== [수정 구간 끝] =====

    if (calcError == "") Serial.println("계산: " + expr + " = " + result);
    else Serial.println("오류: " + calcError);

    Serial2.print(reply + "\r\n");
    Serial.println("회신: " + reply);
  }
}

*/
