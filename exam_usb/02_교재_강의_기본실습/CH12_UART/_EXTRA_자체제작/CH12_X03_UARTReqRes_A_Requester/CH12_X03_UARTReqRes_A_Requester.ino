/*
 * ==================================================================
 * 코드명   : CH12_X03_UARTReqRes_A_Requester
 * 분류     : [자체] 보충 — NodeMCU↔NodeMCU UART 요청/응답 (A = 요청 보드)
 * 구현 기능: A 가 "TEMP?" 요청을 보내면 B(CH12_X04)가 "TEMP=24.5" 처럼 응답.
 *            ① 주기 자동 요청(AUTO_INTERVAL, 0 이면 끔) ② 시리얼 모니터 입력을 그대로 요청으로 송신
 *            (TEMP? / LED ON / LED OFF / 아무 문자열) ③ 응답 대기 시간 초과 시 "응답 없음" 출력
 * 장/주차  : 12장 시리얼 통신 / 12주 (13장 GET 요청-응답 구조의 유선판)
 * 출처     : 자체 작성. 구조 참고: 교재 실험 13-3 GET→응답(@GET#TMP! → @TMP#30!)
 * 준비 부품: NodeMCU 2, 점퍼선 3
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(TX) → B D6(RX) / A D6(RX) ← B D7(TX) / A GND ─ B GND (공통 GND 필수)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄" / 보드 간 링크 9600 bps
 * 입력 예시: TEMP?   /   LED ON   /   LED OFF
 * 예상 출력: [요청] TEMP?
 *            [응답] TEMP=24.5   (왕복 35 ms)
 *            (B 가 꺼져 있으면) [오류] 응답 없음 (1000 ms 초과)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 요청 문자열, 자동 요청 주기, 대기 시간, 핀, 속도
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12                         // D6(GPIO12) ← 상대 TX
#define TxPin 13                         // D7(GPIO13) → 상대 RX
const long SERIAL_BAUD = 115200;          // PC 시리얼 모니터 속도
const long LINK_BAUD = 9600;              // 보드 간 링크 속도 (B 와 같게)
const String REQ_CMD = "TEMP?";           // 자동 요청 문자열
const unsigned long AUTO_INTERVAL = 5000; // 자동 요청 주기 ms (0 이면 자동 요청 안 함)
const unsigned long RESP_TIMEOUT = 1000;  // 응답 대기 최대 시간 ms
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // 상대 보드 링크

String linkBuf = "";             // 응답 수신 버퍼
bool waiting = false;            // 응답 대기 중인지
unsigned long reqTime = 0;       // 요청 보낸 시각
unsigned long lastTime = 0;      // 마지막 자동 요청 시각

void setup() {
  Serial.begin(SERIAL_BAUD);
  Serial3.begin(LINK_BAUD);
  Serial.println();
  Serial.println("요청 보드 A 준비. TEMP? / LED ON / LED OFF 입력 가능");
}

// 요청 한 줄 송신 + 대기 시작
void sendRequest(String req) {
  Serial3.print(req + "\n");     // 끝에 '\n' → B 가 readStringUntil('\n') 로 받음
  Serial.println("[요청] " + req);
  waiting = true;
  reqTime = millis();
}

// 시리얼 모니터 입력을 요청으로 보냄
void checkMonitor() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) sendRequest(cmd);
  }
}

// B 의 응답 수신 (한 줄 단위)
void checkLink() {
  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') {
      linkBuf.trim();
      if (linkBuf.length() > 0) {
        Serial.print("[응답] " + linkBuf);
        if (waiting) Serial.print("   (왕복 " + String(millis() - reqTime) + " ms)");
        Serial.println();
        // 응답 값만 숫자로 꺼내 쓰는 예: "TEMP=24.5" → 24.5
        if (linkBuf.startsWith("TEMP=")) {
          float t = linkBuf.substring(5).toFloat();
          Serial.println("        → 온도 값(float) = " + String(t, 1));
        }
      }
      linkBuf = "";
      waiting = false;
    }
    else {
      linkBuf += ch;
      if (linkBuf.length() > 100) linkBuf = ""; // 비정상 길이 방지
    }
  }
}

// 응답 시간 초과 검사
void checkTimeout() {
  if (waiting && millis() - reqTime > RESP_TIMEOUT) {
    Serial.println("[오류] 응답 없음 (" + String(RESP_TIMEOUT) + " ms 초과) — 배선(TX↔RX 교차, GND)·속도 확인");
    waiting = false;
    linkBuf = "";
  }
}

void loop() {
  checkMonitor();
  checkLink();
  checkTimeout();

  // 주기 자동 요청 (대기 중이 아닐 때만)
  if (AUTO_INTERVAL > 0 && !waiting && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    sendRequest(REQ_CMD);
  }
}
