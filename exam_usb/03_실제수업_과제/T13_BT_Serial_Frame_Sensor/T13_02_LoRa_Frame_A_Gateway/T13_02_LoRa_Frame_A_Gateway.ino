/*
 * ==================================================================
 * 코드명   : T13_02_LoRa_Frame_A_Gateway
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 13주(1) 변형: BT 대신 LoRa 로 "!센서명@값#" 프레임 전송 (명령측 A)
 * 구현 기능: 시리얼 모니터에 입력한 프레임(예 !GET@dhtTEMP#)을 그대로 엔드노드(B)로 LoRa 전송.
 *            B 의 응답 프레임 !dhtTEMP@26.3# / !dhtHUMI@40.1# / !ACK@LED# / !ERR@코드# 를 받아 해석해서 출력.
 *            GET 요청 후 3초 안에 응답이 없으면 "[타임아웃]" 출력. 프레임 형식이 아니면 보내지 않음.
 * 장/주차  : 14장 LoRa + 12~13장 프레임 / 과제 13주(1) 변형 (LoRa 확정 출제 대비)
 * 출처     : survey/TASKS.md 13.png(프레임 표), LORA_PROTOCOL.md §3(공통 블록)·§4(프레임 "!CMD@VAL#" 과제 13주 스타일),
 *            original_code/CH14 sendData()/AT 설정
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: T13_02_LoRa_Frame_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116(A) / 상대 115(B) / NETWORKID 6
 * 메시지   : A→B "!LED@ON#", "!LED@OFF#", "!LEDPWM@512#", "!GET@dhtTEMP#", "!GET@dhtHUMI#"
 *            B→A "!ACK@LED#", "!ACK@LEDPWM#", "!dhtTEMP@26.3#", "!dhtHUMI@40.1#", "!ERR@코드#"
 * 입력 예시/예상 출력:
 *   [A 모니터] > !GET@dhtTEMP#              [B 모니터] [LoRa] !GET@dhtTEMP#
 *              [송신] !GET@dhtTEMP#                    [송신] !dhtTEMP@26.3#      B LCD: SENSOR: dhtTEMP / VALUE : 26°C
 *              [수신] !dhtTEMP@26.3# (RSSI -40)
 *              온도 = 26.3 °C
 *   > !LED@ON#  → [수신] !ACK@LED# → B 가 LED 명령 실행 완료
 *   > LED ON    → [무효] 프레임 형식이 아님 (예: !LED@ON#)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 프레임 문자(B 와 동일하게), REPLY_TIMEOUT
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6       // 두 보드 동일
const char START_CH = '!';   // 시작문자
const char SEP_CH   = '@';   // 구분자
const char END_CH   = '#';   // 종료문자
const unsigned long REPLY_TIMEOUT = 3000;   // GET 응답 대기 시간(ms)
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

boolean waitingReply = false;   // GET 응답 기다리는 중
unsigned long requestTime = 0;  // GET 요청 보낸 시각

// 받은 응답 프레임 하나를 해석해서 출력
void showReply(String name, String value) {
  if (name == "dhtTEMP")      Serial.println("온도 = " + value + " °C");
  else if (name == "dhtHUMI") Serial.println("습도 = " + value + " %");
  else if (name == "ACK")     Serial.println("B 가 " + value + " 명령 실행 완료");
  else if (name == "ERR")     Serial.println("B 오류: " + value);
  else                        Serial.println("기타 응답: " + name + " = " + value);
}

// 페이로드 안의 모든 "!이름@값#" 프레임을 찾아 해석
void parseReplies(String rx) {
  int pos = 0;
  while (true) {
    int st = rx.indexOf(START_CH, pos);
    if (st < 0) break;
    int sp = rx.indexOf(SEP_CH, st + 1);
    int en = rx.indexOf(END_CH, st + 1);
    if (sp < 0 || en < 0 || sp > en) { Serial.println("[무효 응답] " + rx.substring(st)); break; }
    String name = rx.substring(st + 1, sp);
    String value = rx.substring(sp + 1, en);
    showReply(name, value);
    if (name == "dhtTEMP" || name == "dhtHUMI" || name == "ERR") waitingReply = false;
    pos = en + 1;
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  Serial.println("A(" + String(MY_ADDRESS) + ") 준비. 프레임 입력: !LED@ON#  !LED@OFF#  !LEDPWM@512#  !GET@dhtTEMP#  !GET@dhtHUMI#");
}

void loop() {
  // 1) 시리얼 모니터 프레임 → B 로 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      if (cmd.charAt(0) != START_CH || cmd.indexOf(SEP_CH) < 0 || !cmd.endsWith(String(END_CH))) {
        Serial.println("[무효] 프레임 형식이 아님 (예: !LED@ON#)");
      } else {
        loraSend(PEER_ADDRESS, cmd);
        if (cmd.indexOf("GET") == 1) { waitingReply = true; requestTime = millis(); }
      }
    }
  }

  // 2) B 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    parseReplies(rx);
  }

  // 3) GET 응답 타임아웃
  if (waitingReply && millis() - requestTime > REPLY_TIMEOUT) {
    waitingReply = false;
    Serial.println("[타임아웃] B 응답 없음 (B 전원·주소·NETWORKID 확인)");
  }
}
