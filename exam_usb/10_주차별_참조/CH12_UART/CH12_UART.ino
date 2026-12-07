// ============================================================
// CH12_UART — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: UART 프레임, @CMD#VAL!, LED, RGB → CH12_UART_A/CH12_UART_A.ino
// B_A: UART, 보드간, 송신 → CH12_UART_B_A/CH12_UART_B_A.ino
// B_B: UART, 보드간, 수신 → CH12_UART_B_B/CH12_UART_B_B.ino
// C_A: UART, 계산기, 식 전송 → CH12_UART_C_A/CH12_UART_C_A.ino
// C_B: UART, 계산기, 계산 회신 → CH12_UART_C_B/CH12_UART_C_B.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// ============================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간: 핀/보레이트] =====
#define RxPin 12    // D6(GPIO12) ← 상대방 TX
#define TxPin 14    // D5(GPIO14) → 상대방 RX
#define UART2_BAUD 9600   // 보드 간 보레이트 (안정: 9600, 빠름: 115200)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial2(RxPin, TxPin);

// RGB 핀 (필요 시)
#define ledPin  14  // D5 — 외부 LED (양논리)
#define PIN_R   13  // D7 (GPIO13)
#define PIN_G   15  // D8 (GPIO15)
#define PIN_B   16  // D0 (GPIO16)

// ================================================================
//  공통 블록 끝
// ================================================================


// ================================================================
//  패턴 A (메인, compilable) — @CMD#VAL! 프레임 파싱 → LED/RGB 제어
//  용도: 시리얼 모니터에서 @LED#1! 등 입력 → LED/RGB 제어
//  시리얼 모니터: 115200 / 줄끝: 아무거나 (! 로 프레임 끝 감지)
// ================================================================

String frameStr  = "";
bool   catchFrame = false;

void processFrame(String cmd, String val) {
  Serial.println("CMD=" + cmd + " VAL=" + val);
  // ===== [시험 수정 구간: 명령 분기] =====
  if (cmd == "LED") {
    if (val == "1") {
      digitalWrite(ledPin, HIGH);
      Serial.println("→ LED ON");
    } else if (val == "0") {
      digitalWrite(ledPin, LOW);
      Serial.println("→ LED OFF");
    }
  } else if (cmd == "RGB") {
    // VAL = "RRRGGGSBB" 각 3자리 (예: "255000128")
    if (val.length() >= 9) {
      int r = val.substring(0, 3).toInt();
      int g = val.substring(3, 6).toInt();
      int b = val.substring(6, 9).toInt();
      analogWrite(PIN_R, r);
      analogWrite(PIN_G, g);
      analogWrite(PIN_B, b);
      Serial.println("→ RGB R=" + String(r) + " G=" + String(g) + " B=" + String(b));
    } else {
      Serial.println("RGB 형식 오류 (9자리 필요)");
    }
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW);
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  Serial.println("UART 프레임 파싱 준비");
  Serial.println("입력 형식: @LED#1! / @LED#0! / @RGB#255000000!");
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch != '!') {
      frameStr += ch;
    } else {
      catchFrame = true;
    }
  }

  if (catchFrame) {
    int atIdx   = frameStr.indexOf('@');
    int hashIdx = frameStr.indexOf('#');
    if (atIdx >= 0 && hashIdx > atIdx) {
      String cmd = frameStr.substring(atIdx + 1, hashIdx);
      String val = frameStr.substring(hashIdx + 1);
      processFrame(cmd, val);
    } else {
      Serial.println("프레임 오류: " + frameStr);
    }
    catchFrame = false;
    frameStr   = "";
  }
}


// ================================================================
//  패턴 B — SoftwareSerial 보드 간 UART 통신 (A→B 메시지 전달)
//  용도: A보드에서 모니터 입력 → B보드로 전달 → B보드 모니터 출력
//  연결: A_D5(TX)→B_D6(RX) / A_D6(RX)←B_D5(TX) / GND↔GND
// ================================================================
/*
// ---- A보드 (송신) ----
// Serial2.begin(UART2_BAUD) 후 모니터 입력을 Serial2로 전달

void setup() {
  Serial.begin(115200);
  Serial2.begin(UART2_BAUD);
  Serial.println("A보드 준비. 메시지 입력 후 Enter:");
}

void loop() {
  // 모니터 → B보드 전송
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.length() > 0) {
      Serial2.print(msg + "\r\n");
      Serial.println("전송: " + msg);
    }
  }
  // B보드 → 모니터 출력 (응답 있을 경우)
  if (Serial2.available()) {
    String reply = Serial2.readStringUntil('\n');
    reply.trim();
    if (reply.length() > 0) Serial.println("수신(B): " + reply);
  }
}
*/

/*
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


// ================================================================
//  패턴 C — UART 계산기 (A: 식 전송, B: 계산 회신)
//  용도: A보드 모니터 "12+34" 입력 → B로 전송 → B가 계산 → "RES=46" 회신
//  메시지 형식: A→B 평문 "12+34" / B→A "RES=46" or "ERR=DIV0"
//  연결: A_D5(TX)→B_D6(RX) / A_D6(RX)←B_D5(TX) / GND↔GND
// ================================================================
/*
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

// ---- A보드 (식 전송, 결과 수신) ----
// void setup() {
//   Serial.begin(115200);
//   Serial2.begin(UART2_BAUD);
//   Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2, 7-1):");
// }
// void loop() {
//   // 모니터 입력 → B보드로 전송
//   if (Serial.available()) {
//     String expr = Serial.readStringUntil('\n');
//     expr.trim();
//     if (expr.length() > 0) {
//       Serial2.print(expr + "\r\n");
//       Serial.println("전송: " + expr);
//     }
//   }
//   // B보드 결과 수신
//   if (Serial2.available()) {
//     String res = Serial2.readStringUntil('\n');
//     res.trim();
//     if (res.length() > 0) {
//       Serial.println("결과: " + res);
//       if (res.startsWith("RES=")) Serial.println("= " + res.substring(4));
//       else if (res.startsWith("ERR=")) Serial.println("오류: " + res.substring(4));
//     }
//   }
// }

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
