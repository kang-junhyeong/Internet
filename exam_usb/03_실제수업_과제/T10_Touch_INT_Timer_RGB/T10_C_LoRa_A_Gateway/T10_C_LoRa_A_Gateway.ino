/*
 * ==================================================================
 * 코드명   : T10_C_LoRa_A_Gateway
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 10주를 MQTT 대신 LoRa로 (A 게이트웨이 = MQTT 앱 Text Log 모니터 역할)
 * 구현 기능: B(115)가 보내는 @COLOR#RED! / GREEN / BLUE / OFF / RELEASE 를 받아
 *            "[Text Log] RED" … "[Text Log] 꺼짐(터치 해제)" 로 출력 (+ 받은 시각 ms 표시로 1초 간격 확인).
 *            A 시리얼에서 STATUS 입력 → B 현재 상태 요청.
 * 장/주차  : 14장 LoRa + 8·9장 인터럽트 / 과제 10주
 * 출처     : survey/TASKS.md 10.png, LORA_PROTOCOL.md §3·§4
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: T10_C_LoRa_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (B에서 터치) / STATUS
 * 예상 출력:
 *   [A 모니터]                                   [B 모니터]
 *   [수신] @COLOR#RED! (RSSI -40)                터치 시작 → LED : RED / [송신] @COLOR#RED!
 *   [Text Log] RED  (t=12034ms)
 *   [수신] @COLOR#GREEN! … [Text Log] GREEN  (t=13036ms)
 *   [수신] @COLOR#RELEASE! … [Text Log] 꺼짐(터치 해제)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORKID
 * 원본 대비: 과제 원문의 MQTT 앱 Text Log → LoRa 수신 + 시리얼 출력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== 공통 코드 블록 끝 =====

// 색 코드 → Text Log 표시 문자열
String logName(String c) {
  if (c == "OFF")     return "꺼짐";
  if (c == "RELEASE") return "꺼짐(터치 해제)";
  return c;   // RED / GREEN / BLUE / WHITE
}

// B 메시지 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  int sep = rx.indexOf('#');
  if (!(rx.startsWith("@") && rx.endsWith("!") && sep > 0)) return;
  String name = rx.substring(1, sep);
  String value = rx.substring(sep + 1, rx.length() - 1);
  if (name == "COLOR") Serial.println("[Text Log] " + logName(value) + "  (t=" + String(millis()) + "ms)");
  else Serial.println(name + " : " + value);
}

void setup() {
  Serial.begin(115200);
  loraSetup(); // 주소 116
  Serial.println("=== 과제 10주 LoRa판 A(모니터): B에서 터치하면 색 로그 표시, STATUS 입력 가능 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) { Serial.println("> " + cmd); loraSend(PEER_ADDRESS, cmd); }
  }
}
