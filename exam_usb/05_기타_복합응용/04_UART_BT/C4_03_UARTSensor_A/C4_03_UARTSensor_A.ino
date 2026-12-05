/*
 * ==================================================================
 * 코드명   : C4_03_UARTSensor_A
 * 분류     : [자체] 12장 UART 보드↔보드 센서 요청/응답 — A 보드(요청자)
 * 구현 기능: A 시리얼 모니터에 TEMP / HUMI / LIGHT / ALL 입력 → B 에 요청 송신 →
 *            B 응답 "TEMP=24.5" 등을 받아 "온도 : 24.5 C" 처럼 한글로 출력.
 *            AUTO 5 → 5초마다 ALL 자동 요청, AUTO 0 → 자동 요청 끔.
 *            REPLY_TIMEOUT 안에 응답 없으면 "응답 없음" 출력.
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 자체 제작 (SoftwareSerial Serial3(12,13): original_code/CH13/CH13-01_SoftwareSerial_snippet_lec.txt)
 * 준비 부품: NodeMCU 1(A) + 상대 B(센서 보드) 1, 점퍼선 3
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(GPIO13, TX) → B D6(RX) / A D6(GPIO12, RX) ← B D7(TX) / A GND ─ B GND (공통 GND 필수)
 *            상대 스케치: C4_03_UARTSensor_B
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / 링크 9600 bps
 * 입력 예시: TEMP   /   humi   /   LIGHT   /   ALL   /   AUTO 5   /   AUTO 0
 * 예상 출력: [A->B] TEMP
 *            [B->A] TEMP=24.5   →  온도 : 24.5 C
 *            [B->A] ALL=T:24.5,H:40.1,L:123.3  →  온도 : 24.5 C / 습도 : 40.1 % / 조도 : 123.3
 *            [B->A] ERR=SENSOR  →  B 센서 읽기 실패
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 링크 속도, 응답 대기 시간
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                          // D6 수신 ← B 의 D7
#define TxPin 13                          // D7 송신 → B 의 D6
const long LINK_BAUD = 9600;              // 링크 속도 (B 와 같게)
const unsigned long REPLY_TIMEOUT = 2000; // 응답 대기 시간(ms)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);

String linkBuf = "";
boolean waiting = false;
unsigned long sendTime = 0;
unsigned long autoInterval = 0;   // 자동 요청 주기(ms), 0 = 끔
unsigned long lastAuto = 0;

// 요청 송신
void sendRequest(String req) {
  Serial3.print(req + "\n");
  Serial.println("[A->B] " + req);
  waiting = true;
  sendTime = millis();
}

// "T:24.5,H:40.1,L:123.3" 같은 ALL 값 해석
void printAll(String v) {
  String out = "";
  while (v.length() > 0) {
    int comma = v.indexOf(',');
    String item = (comma >= 0) ? v.substring(0, comma) : v;   // "T:24.5"
    v = (comma >= 0) ? v.substring(comma + 1) : "";
    int colon = item.indexOf(':');
    if (colon < 0) continue;
    String k = item.substring(0, colon);
    String val = item.substring(colon + 1);
    if (out.length() > 0) out += " / ";
    if (k == "T") out += "온도 : " + val + " C";
    else if (k == "H") out += "습도 : " + val + " %";
    else if (k == "L") out += "조도 : " + val;
    else out += k + " : " + val;
  }
  Serial.println("  →  " + out);
}

// B 응답 한 줄 해석 ("키=값")
void handleReply(String line) {
  line.trim();
  if (line.length() == 0) return;
  waiting = false;
  Serial.println("[B->A] " + line);
  int eq = line.indexOf('=');
  if (eq < 0) { Serial.println("  →  (형식 오류)"); return; }
  String key = line.substring(0, eq);
  String val = line.substring(eq + 1);
  if (key == "TEMP") Serial.println("  →  온도 : " + val + " C");
  else if (key == "HUMI") Serial.println("  →  습도 : " + val + " %");
  else if (key == "LIGHT") Serial.println("  →  조도 : " + val);
  else if (key == "ALL") printAll(val);
  else if (key == "ERR") {
    if (val == "SENSOR") Serial.println("  →  B 센서 읽기 실패");
    else if (val == "CMD") Serial.println("  →  B 가 모르는 요청 (TEMP/HUMI/LIGHT/ALL)");
    else Serial.println("  →  오류 " + val);
  }
  else Serial.println("  →  " + key + " : " + val);
}

// 1회 실행
void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  Serial.println();
  Serial.println("UART 센서 요청자 A 준비 — TEMP / HUMI / LIGHT / ALL / AUTO n (n초, 0=끔)");
}

// 반복: 입력 → 요청 / 자동 요청 / 응답 수신 / 시간 초과
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.startsWith("AUTO")) {
      String n = cmd.substring(4);
      n.trim();
      autoInterval = (unsigned long)n.toInt() * 1000UL;
      lastAuto = millis();
      if (autoInterval == 0) Serial.println("자동 요청 끔");
      else Serial.println("자동 요청: " + String(autoInterval / 1000) + "초마다 ALL");
    }
    else if (cmd.length() > 0) {
      sendRequest(cmd);   // 모르는 요청도 그대로 보냄 → B 가 ERR=CMD 응답
    }
  }

  if (autoInterval > 0 && !waiting && millis() - lastAuto >= autoInterval) {
    lastAuto = millis();
    sendRequest("ALL");
  }

  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') { handleReply(linkBuf); linkBuf = ""; }
    else if (linkBuf.length() < 100) linkBuf += ch;
  }

  if (waiting && millis() - sendTime >= REPLY_TIMEOUT) {
    Serial.println("응답 없음 (TX/RX 교차, 공통 GND, 링크 속도, B 업로드 확인)");
    waiting = false;
  }
}
