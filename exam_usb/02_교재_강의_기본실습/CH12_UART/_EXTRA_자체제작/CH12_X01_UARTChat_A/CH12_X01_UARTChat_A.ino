/*
 * ==================================================================
 * 코드명   : CH12_X01_UARTChat_A
 * 분류     : [자체] 보충 — 수업 원문에 없는 NodeMCU↔NodeMCU UART 직결 채팅 (A 보드용)
 * 구현 기능: 보드 A 와 보드 B 를 SoftwareSerial 로 교차 연결해 양방향 채팅.
 *            각 보드의 시리얼 모니터(창 2개)에 입력한 문장이 상대 보드 시리얼 모니터에 표시됨.
 *            (LoRa 없이 "시리얼 모니터 두 개 띄워 통신" 시나리오를 연습하는 용도)
 * 장/주차  : 12장 시리얼 통신(교차 연결 + 속도 일치 원칙) / 12주
 * 출처     : 자체 작성. 원리: 강의 p.6~8 "송수신 선 교차 연결 + 통신속도 일치",
 *            SoftwareSerial 사용법 강의 p.45 (Serial3(12,13))
 * 준비 부품: NodeMCU 2 (A, B), 점퍼선 3, USB 케이블 2, PC 1~2대
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(GPIO13, TX) → B D6(GPIO12, RX)
 *            A D6(GPIO12, RX) ← B D7(GPIO13, TX)
 *            A GND ─ B GND  (반드시 공통 GND!)
 *            상대 보드 쪽 스케치: CH12_X02_UARTChat_B (내용 동일, MY_NAME 만 다름)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / 보드 간 링크 9600 bps
 * 입력 예시: (A 창) hello B
 * 예상 출력: A 창: [나 A] hello B        B 창: [상대] hello B
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 보드 이름, 링크 속도, 핀
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 *
 * [팁] 한 PC 에서 두 보드를 쓰면 Arduino IDE 2.x 는 시리얼 모니터 창을 하나만 띄우기 쉬움 →
 *      IDE 를 두 번 실행(새 창)하거나 PuTTY/다른 터미널로 두 번째 COM 포트를 연다.
 * [주의] 두 보드의 링크 속도(LINK_BAUD)가 같아야 한다. TX↔RX 교차, GND 공통.
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
const String MY_NAME = "A";     // 이 보드 이름 (B 보드 스케치는 "B")
#define RxPin 12                // D6(GPIO12) 소프트웨어 시리얼 수신 핀 ← 상대 TX
#define TxPin 13                // D7(GPIO13) 소프트웨어 시리얼 송신 핀 → 상대 RX
const long SERIAL_BAUD = 115200; // PC 시리얼 모니터 속도
const long LINK_BAUD = 9600;     // 보드↔보드 UART 링크 속도 (양쪽 동일하게)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // 상대 보드와 연결되는 SoftwareSerial 인스턴스

String linkBuf = ""; // 상대 보드에서 받은 문자를 모으는 버퍼

void setup() {
  Serial.begin(SERIAL_BAUD);  // PC 시리얼 모니터
  Serial3.begin(LINK_BAUD);   // 상대 보드와 UART 링크
  Serial.println();
  Serial.println("UART 채팅 보드 " + MY_NAME + " 준비 (링크 " + String(LINK_BAUD) + " bps)");
  Serial.println("문장을 입력하고 Enter → 상대 보드 시리얼 모니터에 표시");
}

// 시리얼 모니터 입력 → 상대 보드로 송신
void sendFromMonitor() {
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n'); // '\n' 전까지 읽기
    msg.trim();                                // '\r' 등 제거
    if (msg.length() == 0) return;             // 빈 줄 무시
    Serial3.print(msg + "\n");                 // 상대에게 한 줄 송신 (끝에 '\n' 붙임)
    Serial.println("[나 " + MY_NAME + "] " + msg);
  }
}

// 상대 보드 수신 → 한 줄 완성되면 시리얼 모니터에 출력
void receiveFromLink() {
  while (Serial3.available()) {
    char ch = Serial3.read();       // 1바이트 읽기
    if (ch == '\n') {               // 줄 끝이면 출력
      linkBuf.trim();
      if (linkBuf.length() > 0) Serial.println("[상대] " + linkBuf);
      linkBuf = "";
    }
    else {
      linkBuf += ch;                // 문자 누적
      if (linkBuf.length() > 200) { // 너무 길면(줄 끝 누락) 강제 출력
        Serial.println("[상대] " + linkBuf);
        linkBuf = "";
      }
    }
  }
}

void loop() {
  sendFromMonitor();
  receiveFromLink();
}
