/*
 * ==================================================================
 * 코드명   : CH13_X01_BT_ATRelay_Baud
 * 분류     : [자체] 보충 — 교재 13-1 AT 중계를 속도 변경·속도 찾기 기능으로 확장
 * 구현 기능: 시리얼 모니터 ↔ HC-06 양방향 중계 (AT 설정, 폰과 연결 후에는 채팅도 가능)
 *            + '#' 로 시작하는 줄은 HC-06 으로 보내지 않고 NodeMCU 자체 명령으로 처리
 *              #BAUD 57600 → NodeMCU 쪽 Serial3 속도만 바꿈 (AT+BAUD 로 모듈 속도를 바꾼 직후 사용)
 *              #FIND       → 1200~115200 을 차례로 "AT" 보내 OK 응답하는 속도를 찾음 (속도 잊었을 때)
 *              #HELP       → 도움말
 * 장/주차  : 13장 블루투스 / 12주, 과제 13주(1) BT 설정
 * 출처     : 자체 작성. 기반: 교재 실험 13-1 (ESP8266_BT_ATcommand), AT 표 강의 p.43 = 교재 표 13.4
 * 준비 부품: NodeMCU 1, HC-06 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3.3V, GND-GND, TXD → D6(GPIO12, RxPin), RXD ← D7(GPIO13, TxPin)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄"(Newline) / HC-06 시작 속도 BT_BAUD(기본 9600)
 * 입력 예시: AT  /  AT+NAMEkhj9080  /  AT+PIN1183  /  AT+BAUD7  /  #BAUD 57600  /  #FIND
 * 예상 출력: AT : OK  /  AT+NAMEkhj9080 : OKsetname  /  AT+PIN1183 : OKsetPIN  /  AT+BAUD7 : OK57600
 *            [설정] Serial3 속도 → 57600 bps   /   [찾기] 57600 bps 에서 OK 응답
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → BT_BAUD(모듈 현재 속도), SEND_CRLF
 * 원본 대비: 해당 없음(자체 작성; 13-1 의 중계 구조·변수명 유지)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 *
 * [과제 13주 BT 설정 순서 예 — 휴대폰 010-9080-1183 → 이름 khj9080, PIN 1183, 57600]
 *   (자기 번호로 바꿀 것. 폰과 연결 끊긴 상태 = HC-06 LED 깜빡임 상태에서 진행)
 *   1) BT_BAUD 9600(공장 초기값)으로 업로드, 시리얼 모니터 115200 / "새 줄"
 *   2) AT              → OK
 *   3) AT+NAMEkhj9080  → OKsetname
 *   4) AT+PIN1183      → OKsetPIN
 *   5) AT+BAUD7        → OK57600     (이때부터 모듈은 57600)
 *   6) #BAUD 57600     → NodeMCU 쪽도 57600 으로 맞춤 → AT → OK 로 확인
 *   7) 이후 제어 스케치(CH13_X02 등)는 Serial3.begin(57600)
 *
 * [AT 커맨드 표 — 강의 p.43 = 교재 표 13.4 (HC-06 linvor 펌웨어)]
 *   AT          → OK            AT+NAMEname → OKsetname (초기 이름 HC-06)
 *   AT+PINxxxx  → OKsetPIN (초기 1234)       AT+VERSION → OKlinorV1.8
 *   AT+BAUDn    → OK<속도> (초기 9600)
 *   | n | 속도   | n | 속도   | n | 속도    | n | 속도    |
 *   | 1 | 1200   | 4 | 9600   | 7 | 57600   | A | 460800  |
 *   | 2 | 2400   | 5 | 19200  | 8 | 115200  | B | 921600  |
 *   | 3 | 4800   | 6 | 38400  | 9 | 230400  | C | 1382400 |
 *   ※ SoftwareSerial 은 115200 이하만 권장 (그 이상은 수신 오류 가능)
 *   ※ HC-06 linvor 는 줄 끝 문자 없이 명령을 받음 → SEND_CRLF=false.
 *     "AT+NAME=..." 형식에 "\r\n" 이 필요한 다른 펌웨어(HC-05, 일부 신형 HC-06)는 SEND_CRLF=true.
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 (← HC-06 TXD)
#define TxPin 13                 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 (→ HC-06 RXD)
long BT_BAUD = 9600;             // HC-06 현재 속도: 9600(초기) / 38400(AT+BAUD6) / 57600(AT+BAUD7)
const bool SEND_CRLF = false;    // HC-06(linvor)=false, HC-05/신형=true
const long SERIAL_BAUD = 115200; // 시리얼 모니터 속도
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

const long baudList[] = {9600, 38400, 57600, 115200, 19200, 4800, 2400, 1200}; // #FIND 시도 순서

void setup() {
  Serial.begin(SERIAL_BAUD);   // 시리얼 모니터
  Serial3.begin(BT_BAUD);      // HC-06
  Serial.println();
  Serial.println("BT AT 중계 준비 — Serial3 " + String(BT_BAUD) + " bps. #HELP 로 도움말");
}

// Serial3 속도 변경 (NodeMCU 쪽만)
void setBtBaud(long baud) {
  BT_BAUD = baud;
  Serial3.end();
  Serial3.begin(BT_BAUD);
  Serial.println("[설정] Serial3 속도 → " + String(BT_BAUD) + " bps");
}

// HC-06 으로 명령 송신
void sendToBT(String cmd) {
  if (SEND_CRLF) Serial3.print(cmd + "\r\n");
  else Serial3.print(cmd);
}

// 지정 시간 동안 BT 응답을 모아 돌려줌
String readBT(unsigned long waitMs) {
  String resp = "";
  unsigned long t0 = millis();
  while (millis() - t0 < waitMs) {
    while (Serial3.available()) resp += (char)Serial3.read();
    delay(1);
  }
  return resp;
}

// 여러 속도로 "AT" 를 보내 OK 응답하는 속도 찾기
void findBaud() {
  Serial.println("[찾기] 시작 — 폰과 연결이 끊긴 상태여야 응답함");
  int n = sizeof(baudList) / sizeof(baudList[0]);
  for (int i = 0; i < n; i++) {
    Serial3.end();
    Serial3.begin(baudList[i]);
    delay(50);
    while (Serial3.available()) Serial3.read(); // 남은 데이터 버림
    sendToBT("AT");
    String resp = readBT(1200);                 // HC-06 은 약 1초 뒤 응답
    Serial.println("  " + String(baudList[i]) + " bps → " + (resp.length() ? resp : String("(응답 없음)")));
    if (resp.indexOf("OK") >= 0) {
      BT_BAUD = baudList[i];
      Serial.println("[찾기] " + String(BT_BAUD) + " bps 에서 OK 응답 → 이 속도로 유지");
      return;
    }
  }
  Serial.println("[찾기] 실패 — 배선(TXD→D6, RXD←D7), 전원, 폰 연결 해제 확인");
  Serial3.end();
  Serial3.begin(BT_BAUD);
}

// '#' 로 시작하는 NodeMCU 자체 명령 처리
void localCommand(String cmd) {
  cmd.toUpperCase();
  if (cmd.startsWith("#BAUD")) {
    long b = cmd.substring(5).toInt();
    if (b >= 1200 && b <= 115200) setBtBaud(b);
    else Serial.println("[오류] 예) #BAUD 57600  (1200~115200)");
  }
  else if (cmd == "#FIND") findBaud();
  else {
    Serial.println("#BAUD 속도 : NodeMCU 쪽 Serial3 속도 변경 (예 #BAUD 57600)");
    Serial.println("#FIND      : HC-06 속도 자동 찾기");
    Serial.println("그 외 입력  : 그대로 HC-06 으로 전송 (AT, AT+NAMExxx, AT+PINxxxx, AT+BAUDn, 채팅 문장)");
    Serial.println("현재 Serial3 = " + String(BT_BAUD) + " bps");
  }
}

void loop() {
  if (Serial.available()>0) {                    // 시리얼 모니터로부터 수신
    String cmd = Serial.readStringUntil('\n');   // 커맨드 종료 문자까지 읽음
    cmd.trim();                                  // '\r'·공백 제거 (HC-06 은 '\r' 이 붙으면 인식 못함)
    if (cmd.length() == 0) return;
    if (cmd.charAt(0) == '#') {                  // 자체 명령
      localCommand(cmd);
    }
    else {
      Serial.println();
      Serial.print(cmd + " : ");                 // 교재 13-1 과 같은 표시 형식
      sendToBT(cmd);                             // HC-06 으로 송신
    }
  }

  while (Serial3.available()) {                  // HC-06 응답 / 폰에서 온 문자
    char ch = Serial3.read();
    Serial.print(ch);
  }
}
