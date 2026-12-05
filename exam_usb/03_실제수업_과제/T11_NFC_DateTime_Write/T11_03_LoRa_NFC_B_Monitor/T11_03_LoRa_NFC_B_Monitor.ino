/*
 * ==================================================================
 * 코드명   : T11_03_LoRa_NFC_B_Monitor
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 11주(1) 변형: 태그 보드(A)에 LoRa 로 명령을 보내고 쓰기 결과·UID 를 받는 모니터 보드
 * 구현 기능: 시리얼 입력 "1"~"5", "0", "2026/12/09 10:15:00"(시계 맞추기) → 태그 보드(A)로 LoRa 전송
 *            A 가 보낸 "RES=WRITE,<UID>,OK,<날짜 시간>" / "RES=ERASE62,..." / "RES=READ,..." / "RES=INFO,..." / "TAG,<UID>" 를
 *            한글로 풀어서 출력
 * 장/주차  : 14장 LoRa + 11장 NFC / 과제 11주(1) 변형
 * 출처     : LORA_PROTOCOL.md §3(공통 블록)·§5(이 보드는 기본 핀 D6/D5), original_code/CH14 sendData()/AT 설정
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: T11_03_LoRa_NFC_A_TagNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)   (이 보드는 RC522 가 없어 기본 핀 사용)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : B→A "1"~"5", "0", "T2026/12/09 10:15:00"   /   A→B "RES=...", "TAG,<UID>"
 * 입력 예시/예상 출력:
 *   > 2026/12/09 10:15:00 → [송신] T2026/12/09 10:15:00 → [수신] RES=CLOCK,OK,2026/12/09 10:15:00 → A 시계 설정 완료
 *   > 1 → [송신] 1  (A 에 태그를 댐) → [수신] RES=WRITE,04A1B2C3,OK,2026/12/09 10:15:07
 *         → 쓰기 성공  UID 04A1B2C3 : 2026/12/09 10:15:07
 *   > 5 → [수신] RES=READ,04A1B2C3,2026/12/09,10:15:07 → 태그 내용  UID 04A1B2C3 : 날짜 2026/12/09, 시간 10:15:07
 *   (기능 0 상태에서 태그) [수신] TAG,04A1B2C3 → 태그 감지 UID 04A1B2C3
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (모니터 보드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (태그 보드)
#define NETWORK_ID   6       // 두 보드 동일
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== LoRa 공통 코드 블록 끝 =====

// 콤마로 나눈 n 번째 항목 (0부터)
String field(String s, int n) {
  int start = 0;
  for (int i = 0; i < n; i++) {
    start = s.indexOf(',', start);
    if (start < 0) return "";
    start++;
  }
  int end = s.indexOf(',', start);
  return (end < 0) ? s.substring(start) : s.substring(start, end);
}

// A 결과를 한글로 풀어서 출력
void explain(String rx) {
  if (rx.startsWith("TAG,")) { Serial.println("   → 태그 감지 UID " + field(rx, 1)); return; }
  if (!rx.startsWith("RES=")) { Serial.println("   → (알 수 없는 메시지)"); return; }
  String body = rx.substring(4);          // "WRITE,04A1B2C3,OK,2026/12/09 10:15:07"
  String kind = field(body, 0);
  if (kind == "WRITE") {
    if (field(body, 2) == "OK") Serial.println("   → 쓰기 성공  UID " + field(body, 1) + " : " + field(body, 3));
    else Serial.println("   → 쓰기 실패  UID " + field(body, 1) + " (태그를 너무 빨리 뗐거나 인증 실패)");
  }
  else if (kind.startsWith("ERASE")) Serial.println("   → 블록 " + kind.substring(5) + " 지우기 " + field(body, 2) + "  UID " + field(body, 1));
  else if (kind == "READ")  Serial.println("   → 태그 내용  UID " + field(body, 1) + " : 날짜 " + field(body, 2) + ", 시간 " + field(body, 3));
  else if (kind == "INFO")  Serial.println("   → 태그 정보  UID " + field(body, 1) + ", 종류 " + field(body, 2) + " (전체 덤프는 A 시리얼)");
  else if (kind == "CLOCK") Serial.println("   → A 시계 설정 완료 " + field(body, 2));
  else if (kind == "ERR")   Serial.println("   → A 가 입력을 거부 (0~5 또는 2026/12/09 10:15:00)");
  else Serial.println("   → " + body);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  Serial.println("모니터 보드(" + String(MY_ADDRESS) + ") 준비. 입력: 1 쓰기 / 2,3 지우기 / 4 정보 / 5 읽기 / 0 해제 / 2026/12/09 10:15:00 시계");
}

void loop() {
  // 1) 시리얼 → A 로 명령 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      if (cmd.length() >= 19 && cmd.charAt(4) == '/') cmd = "T" + cmd;   // 시계 맞추기 표시
      loraSend(PEER_ADDRESS, cmd);
      if (cmd.length() == 1) Serial.println("   (A 에 태그를 대세요)");
    }
  }
  // 2) A 결과 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    explain(rx);
  }
}
