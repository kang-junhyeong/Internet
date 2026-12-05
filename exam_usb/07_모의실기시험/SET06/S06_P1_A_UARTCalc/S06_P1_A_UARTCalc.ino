/*
 * ==================================================================
 * 코드명   : S06_P1_A_UARTCalc
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET06 문제 1 (A 보드 = 요청측)
 * 구현 기능: 유선 UART(SoftwareSerial) 계산기 — LoRa 없이 "창 2개 띄워 서로 통신"
 *            ① A 시리얼에 식 입력(12+34) → 프레임 "@CALC#12+34!" 를 B로 전송 (교재 12장 프레임 @CMD#VAL!)
 *            ② B 회신 "@RES#46!" → "결과: 12+34 = 46" / "@ERR#DIV0!" → "오류: DIV0"
 *            ③ ping 입력 → "@PING#0!" 전송, "@PONG#0!" 회신 시 "링크 정상"
 *            ④ 1초 안에 회신 없으면 "응답 없음"
 * 장/주차  : 12장 시리얼 통신(UART, SoftwareSerial) / 12주 + 1장 문자열
 * 출처     : 자체 작성 — SET06/PROBLEM.md, 프레임 @CMD#VAL! 은 교재 12·13장(실험 12-x/13-3),
 *            보드 간 배선·속도는 02_.../CH12_UART/_EXTRA_자체제작/CH12_X03 과 동일
 * 준비 부품: NodeMCU 2, 점퍼선 3   (상대 보드: S06_P1_B_UARTCalc)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(GPIO13, TX) → B D6(GPIO12, RX) / A D6(RX) ← B D7(TX) / A GND ─ B GND (공통 GND 필수, TX↔RX 교차)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄" / 보드 간 링크 9600 bps (A·B 동일)
 * 입력 예시/예상 출력:
 *   [A 모니터] > 12+34                  [B 모니터] [수신] @CALC#12+34!
 *              [송신] @CALC#12+34!                 계산: 12 + 34 = 46
 *              [수신] @RES#46!                     [송신] @RES#46!
 *              결과: 12+34 = 46
 *   7/0 → 오류: DIV0     -2.5*4 → 결과: -2.5*4 = -10.00     ping → 링크 정상
 *   (선 빠짐) 응답 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RxPin/TxPin, LINK_BAUD, 프레임 문자, 타임아웃
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6(GPIO12) ← 상대 TX
#define TxPin 13                 // D7(GPIO13) → 상대 RX
const long LINK_BAUD = 9600;     // 보드 간 속도 (B와 같게)
#define FRAME_START '@'          // 교재 12장 프레임 @CMD#VAL!
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const unsigned long REPLY_TIMEOUT = 1000;   // 회신 대기(ms)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);   // 보드 간 링크
String linkBuf = "";                    // 프레임 수신 버퍼
bool inFrame = false;                   // '@' 이후 수집 중인지
String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;

// 프레임 전송
void sendFrame(String cmd, String val) {
  String f = String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
  Serial3.print(f);
  Serial.println("[송신] " + f);
}

// 링크에서 한 글자씩 받아 프레임 완성되면 true (linkBuf 에 "CMD#VAL" 저장)
bool readFrame() {
  while (Serial3.available()) {
    char c = Serial3.read();
    if (c == FRAME_START) { linkBuf = ""; inFrame = true; }
    else if (c == FRAME_END && inFrame) { inFrame = false; return true; }
    else if (inFrame) linkBuf += c;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  delay(200);
  Serial.println();
  Serial.println("[A] 계산식 입력 (예: 12+34, -2.5*4, 7/0) / ping");
}

void loop() {
  // 1) 시리얼 입력 → 프레임 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      if (cmd == "ping") sendFrame("PING", "0");
      else { lastExpr = cmd; sendFrame("CALC", cmd); }
      waiting = true;
      sendTime = millis();
    }
  }

  // 2) 회신 프레임
  if (readFrame()) processFrame(linkBuf);

  // 3) 타임아웃
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("응답 없음");
  }
}

// ===== [시험 수정 구간: 회신 처리] =====
// "CMD#VAL" 해석
void processFrame(String body) {
  Serial.println("[수신] " + String(FRAME_START) + body + String(FRAME_END));
  waiting = false;
  int sep = body.indexOf(FRAME_SEP);
  if (sep < 0) { Serial.println("프레임 형식 오류"); return; }
  String cmd = body.substring(0, sep);
  String val = body.substring(sep + 1);
  if (cmd == "RES") Serial.println("결과: " + lastExpr + " = " + val);
  else if (cmd == "ERR") Serial.println("오류: " + val);
  else if (cmd == "PONG") Serial.println("링크 정상");
  else Serial.println("알 수 없는 회신: " + body);
}
// ===== [수정 구간 끝] =====
