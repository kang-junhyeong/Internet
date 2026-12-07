// ==============================================================
// [CH12 기능 구성표]
// ┌──────────┬──────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                             │ 분리파일     │
// ├──────────┼──────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ @CMD#VAL! 프레임 파싱 → LED/RGB (시리얼 입력)   │ 없음         │
// │ 패턴 B   │ SoftwareSerial 보드간 통신 A↔B (메시지 전달)    │ 없음         │
// │ 패턴 C   │ UART 계산기 A(식 전송) ↔ B(계산 회신)           │ 없음         │
// └──────────┴──────────────────────────────────────────────────┴──────────────┘
// 시험 전략: 프레임 파싱 → 패턴 A  / 보드간 메시지 → 패턴 B  / 계산기 → 패턴 C
// [주의] LoRa(D5/D6)와 SoftwareSerial(D5/D6) 핀 충돌 → 동시 사용 시 다른 핀 선택
// ==============================================================

// ================================================================
// CH12 UART — 보드간 직렬 통신 + 프레임 파싱 패턴 참조
// 코드명   : CH12_UART
// 기능     : @CMD#VAL! 프레임 파싱 / SoftwareSerial 보드간 통신 / UART 계산기
// 장·주차  : 12장 (UART 직렬 통신)
// 출처     : 교재 12장
// 부품     : ESP8266 NodeMCU 2개, (외부 LED D5, RGB D1/D2/D3 — 선택)
// 라이브러리: SoftwareSerial.h (내장)
// 핀       : 외부 LED D5(GPIO14), RGB R=D1(5) G=D2(4) B=D3(0)
//            SoftwareSerial(12, 14) → RX=D6(GPIO12) TX=D5(GPIO14)
//            ※ LoRa 사용 시 D5/D6 충돌 — 다른 핀으로 변경 필요
// 시리얼   : Serial(모니터) 115200 / Serial2(보드간) 9600 또는 115200
// 인터넷   : 불필요
// 입력 예시: "@LED#1!" "@LED#0!" "@RGB#255000000!"
// 예상 출력: "CMD=LED VAL=1 → LED ON"
// 수정할 부분: 프레임 명령 분기, 핀 번호, Serial2 보레이트
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ----------------------------------------------------------------
// [필기] 교재 12장 프레임 & UART 개념
// ----------------------------------------------------------------
// UART = Universal Asynchronous Receiver/Transmitter
//   - 비동기 직렬 통신. TX → 상대방 RX 교차 연결.
//   - ESP8266: UART0(D1=TX, D3=RX, 모니터용), UART1(D4=TX, 출력 전용)
//   - SoftwareSerial로 임의 핀에 추가 UART 구현 가능
//
// 교재 12장 프레임 구조: @CMD#VAL!
//   @     : 시작 문자
//   CMD   : 명령어 (예: LED, RGB)
//   #     : 명령/값 구분자
//   VAL   : 값 (예: 1, 0, 255000000)
//   !     : 종료 문자
//
//   @LED#1!          → LED ON
//   @LED#0!          → LED OFF
//   @RGB#255000000!  → R=255 G=000 B=000 (각 3자리 고정)
//   @RGB#RRRGGGSBB!  → R=RRR G=GGG B=BBB
//
// 파싱 방법:
//   readStringUntil('!')  → "!" 까지 읽기 (! 는 버려짐)
//   indexOf('@')          → '@' 위치
//   indexOf('#')          → '#' 위치
//   substring(1, hashIdx) → CMD 추출 ('@' 다음부터 '#' 앞)
//   substring(hashIdx+1)  → VAL 추출 ('#' 다음)
//
// 과제 13주 프레임: !CMD@VAL# (BT 사용, CH13 참조)
//
// SoftwareSerial 연결:
//   SoftwareSerial Serial2(RxPin, TxPin)
//   RxPin = 상대방 TX 연결, TxPin = 상대방 RX 연결 (교차)
//   ESP8266 SoftwareSerial 115200: 수신 불안정할 수 있음
//   → 안정 운용 권장 보레이트: 9600~57600
//
// 보드 간 연결 (두 NodeMCU A↔B):
//   A_D5(TX) → B_D6(RX)
//   A_D6(RX) ← B_D5(TX)
//   GND ↔ GND (반드시)
//
// LoRa와 핀 충돌: LoRa도 D5(TX)/D6(RX) 사용
//   UART 보드간 통신과 LoRa 동시 사용 시 다른 핀 선택 필요
// ----------------------------------------------------------------


// ================================================================
//  공통 블록 — 모든 UART 스케치 맨 위에 복사
// ================================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간: 핀/보레이트] =====
#define RxPin 12    // D6(GPIO12) ← 상대방 TX
#define TxPin 14    // D5(GPIO14) → 상대방 RX
#define UART2_BAUD 9600   // 보드 간 보레이트 (안정: 9600, 빠름: 115200)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial2(RxPin, TxPin);

// RGB 핀 (필요 시)
#define ledPin  14  // D5 — 외부 LED (양논리)
#define PIN_R    5  // D1
#define PIN_G    4  // D2
#define PIN_B    0  // D3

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
