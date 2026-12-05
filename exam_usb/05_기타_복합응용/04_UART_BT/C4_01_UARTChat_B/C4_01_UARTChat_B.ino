/*
 * ==================================================================
 * 코드명   : C4_01_UARTChat_B
 * 분류     : [자체] 12장 UART(SoftwareSerial) 보드↔보드 직결 채팅 — B 보드용
 * 구현 기능: NodeMCU 두 대를 SoftwareSerial 로 교차 연결해 양방향 채팅.
 *            A 시리얼 모니터에 친 문장 → B 시리얼 모니터에 "[B<-A] 문장" 표시 (반대도 동일).
 *            특수 명령: /ping → 상대가 자동으로 /pong 응답, 왕복 시간(ms) 출력 (배선 점검용)
 *                       /count → 지금까지 보낸/받은 줄 수 출력
 * 장/주차  : 12장 시리얼 통신 (TX↔RX 교차, 속도 일치, 공통 GND) / 12주
 * 출처     : 자체 제작 (SoftwareSerial Serial3(12,13): original_code/CH13/CH13-01_SoftwareSerial_snippet_lec.txt)
 * 준비 부품: NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(GPIO13, TX) ──→ B D6(GPIO12, RX)
 *            A D6(GPIO12, RX) ←── B D7(GPIO13, TX)
 *            A GND ───────────── B GND   (공통 GND 필수!)
 *            상대 스케치: C4_01_UARTChat_A (MY_NAME/PEER_NAME 만 다름)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / 보드 간 링크 9600 bps (양쪽 동일)
 * 입력 예시: (B 창) hi A      /ping      /count
 * 예상 출력: B 창: [B] hi A                A 창: [A<-B] hi A
 *            B 창: /ping 송신 → [B] pong from A (12 ms)   (A 창: [A<-B] /ping (자동 /pong 응답))
 *            B 창: 보낸 줄 3 / 받은 줄 2
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 보드 이름, 핀, 링크 속도
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * [팁] 한 PC 에 보드 두 대: Arduino IDE 창을 두 개 열어 각각 다른 COM 포트의 시리얼 모니터를 띄운다.
 * ==================================================================
 */
#include <SoftwareSerial.h> // 소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
const String MY_NAME = "B";        // 이 보드 이름
const String PEER_NAME = "A";      // 상대 보드 이름
#define RxPin 12                   // D6(GPIO12) 수신 ← 상대 TX(D7)
#define TxPin 13                   // D7(GPIO13) 송신 → 상대 RX(D6)
const long LINK_BAUD = 9600;       // 보드↔보드 속도 (양쪽 같게)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // 상대 보드와 연결된 SoftwareSerial

String linkBuf = "";          // 링크 수신 버퍼
unsigned long pingTime = 0;   // /ping 보낸 시각
int sentLines = 0;            // 보낸 줄 수
int rcvLines = 0;             // 받은 줄 수

// 1회 실행: 시리얼, 링크 시작
void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  Serial.println();
  Serial.println("UART 채팅 보드 " + MY_NAME + " 준비 (링크 " + String(LINK_BAUD) + " bps, 상대 " + PEER_NAME + ")");
  Serial.println("문장 입력 후 Enter. /ping = 연결 확인, /count = 송수신 줄 수");
}

// 시리얼 모니터 입력 → 상대에게 송신
void sendFromMonitor() {
  if (!Serial.available()) return;
  String msg = Serial.readStringUntil('\n');
  msg.trim();                              // '\r' 제거
  if (msg.length() == 0) return;

  if (msg == "/count") {                   // 로컬 명령
    Serial.println("보낸 줄 " + String(sentLines) + " / 받은 줄 " + String(rcvLines));
    return;
  }
  if (msg == "/ping") pingTime = millis(); // 왕복 시간 측정 시작

  Serial3.print(msg + "\n");               // 한 줄 송신 ('\n' 이 줄 끝 표시)
  sentLines++;
  Serial.println("[" + MY_NAME + "] " + msg);
}

// 상대에게서 받은 한 줄 처리
void handleLine(String line) {
  line.trim();
  if (line.length() == 0) return;
  rcvLines++;
  if (line == "/ping") {                   // 상대의 ping → 자동 pong
    Serial3.print("/pong\n");
    Serial.println("[" + MY_NAME + "<-" + PEER_NAME + "] /ping (자동 /pong 응답)");
  }
  else if (line == "/pong") {
    Serial.println("[" + MY_NAME + "] pong from " + PEER_NAME + " (" + String(millis() - pingTime) + " ms)");
  }
  else {
    Serial.println("[" + MY_NAME + "<-" + PEER_NAME + "] " + line);
  }
}

// 링크 수신: 문자 모아서 '\n' 오면 한 줄 처리
void receiveFromLink() {
  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') {
      handleLine(linkBuf);
      linkBuf = "";
    }
    else {
      linkBuf += ch;
      if (linkBuf.length() > 200) { handleLine(linkBuf); linkBuf = ""; } // 줄 끝 누락 대비
    }
  }
}

// 반복: 송신/수신 처리
void loop() {
  sendFromMonitor();
  receiveFromLink();
}
