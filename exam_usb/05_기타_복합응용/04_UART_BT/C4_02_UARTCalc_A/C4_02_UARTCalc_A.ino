/*
 * ==================================================================
 * 코드명   : C4_02_UARTCalc_A
 * 분류     : [자체] 12장 UART 보드↔보드 계산기 — A 보드(식 입력·결과 표시 담당)
 * 구현 기능: A 시리얼 모니터에 식(예 "12+34")을 입력 → UART 로 B 에 한 줄 송신 →
 *            B 가 계산해 "RES=46" 또는 "ERR=DIV0" 회신 → A 가 "12+34 = 46" / "오류: 0으로 나누기" 출력.
 *            REPLY_TIMEOUT 안에 응답이 없으면 "응답 없음(배선/속도/B 전원 확인)" 출력.
 *            응답을 기다리는 중에 새 식을 입력하면 "이전 응답 대기 중" 안내 후 무시.
 *            (계산·파싱은 B 가 담당 — 음수, 실수, 공백, 0으로 나누기 규칙은 C4_02_UARTCalc_B 헤더 참조)
 * 장/주차  : 12장 시리얼 통신 + 1장 String / 12주
 * 출처     : 자체 제작 (SoftwareSerial Serial3(12,13): original_code/CH13/CH13-01_SoftwareSerial_snippet_lec.txt)
 * 준비 부품: NodeMCU 2 (A, B), 점퍼선 3
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(GPIO13, TX) → B D6(RX) / A D6(GPIO12, RX) ← B D7(TX) / A GND ─ B GND (공통 GND 필수)
 *            상대 스케치: C4_02_UARTCalc_B
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / 링크 9600 bps
 * 입력 예시: 12+34   /   7/0   /   -5*-2   /   1.5 + 2.25   /   abc
 * 예상 출력: [A->B] 12+34
 *            [B->A] RES=46
 *            12+34 = 46
 *            (7/0) [B->A] ERR=DIV0 → 오류: 0으로 나누기
 *            (abc) [B->A] ERR=NOOP → 오류: 연산자 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 링크 속도, 응답 대기 시간
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                        // D6 수신 ← B 의 D7
#define TxPin 13                        // D7 송신 → B 의 D6
const long LINK_BAUD = 9600;            // 링크 속도 (B 와 같게)
const unsigned long REPLY_TIMEOUT = 2000; // 응답 대기 시간(ms)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);

String linkBuf = "";        // 링크 수신 버퍼
String lastExpr = "";       // 마지막으로 보낸 식
boolean waiting = false;    // 응답 대기 중
unsigned long sendTime = 0; // 송신 시각

// 오류 코드 → 한글 설명
String errText(String code) {
  if (code == "DIV0") return "0으로 나누기";
  if (code == "NOOP") return "연산자 없음";
  if (code == "SYNTAX") return "숫자 형식 오류";
  if (code == "MOD") return "% 는 정수만";
  if (code == "EMPTY") return "빈 식";
  return "알 수 없는 오류(" + code + ")";
}

// B 의 응답 한 줄 해석
void handleReply(String line) {
  line.trim();
  if (line.length() == 0) return;
  Serial.println("[B->A] " + line);
  if (line.startsWith("RES=")) {
    Serial.println(lastExpr + " = " + line.substring(4));
  }
  else if (line.startsWith("ERR=")) {
    Serial.println("오류: " + errText(line.substring(4)));
  }
  else {
    Serial.println("(형식이 다른 응답)");
  }
  waiting = false;
}

// 1회 실행
void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  Serial.println();
  Serial.println("UART 계산기 A 준비 — 식을 입력하세요 (예: 12+34, 7/2, -5*-2, 1.5 + 2.25)");
}

// 반복: 식 입력 → 송신 / 응답 수신 / 시간 초과
void loop() {
  // 1) 시리얼 모니터 입력 → B 로 송신
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      if (waiting) {
        Serial.println("이전 응답 대기 중 — 잠시 후 다시 입력");
      }
      else {
        lastExpr = expr;
        Serial3.print(expr + "\n");       // 한 줄 송신
        Serial.println("[A->B] " + expr);
        waiting = true;
        sendTime = millis();
      }
    }
  }

  // 2) B 의 응답 수신
  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') { handleReply(linkBuf); linkBuf = ""; }
    else if (linkBuf.length() < 100) linkBuf += ch;
  }

  // 3) 응답 시간 초과
  if (waiting && millis() - sendTime >= REPLY_TIMEOUT) {
    Serial.println("응답 없음 (TX/RX 교차, 공통 GND, 링크 속도, B 업로드 확인)");
    waiting = false;
  }
}
