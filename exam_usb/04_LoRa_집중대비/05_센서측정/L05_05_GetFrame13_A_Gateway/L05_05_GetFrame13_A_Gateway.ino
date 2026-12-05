/*
 * ==================================================================
 * 코드명   : L05_05_GetFrame13_A_Gateway
 * 분류     : [자체] 과제 13주 프레임(!이름@값#) LoRa 게이트웨이
 * 구현 기능: 게이트웨이(116). 모니터 입력을 과제 13주 요청 프레임으로 B(115)에 송신하고
 *            "!dhtTEMP@24.5#" 응답을 해석해 과제 LCD 형식("SENSOR : dhtTEMP / VALUE : 24.5 C")으로 출력
 *            입력: '!'로 시작하면 그대로 송신 / 줄임말 T, H, TH, TMP / 센서명(dhtTEMP, dhtTemp …) → !GET@센서명#
 * 장/주차  : 14장 LoRa + 과제 13주(1)·6주 / 13~14주
 * 출처     : 자체 제작 (근거: survey/TASKS.md 13.png, 6.png, CH14-06_RxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1 (짝: L05_05_GetFrame13_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: !GET@dhtTEMP#   /   T   /   H   /   TH   /   TMP   /   dhtTempHumi
 * 예상 출력: [A 모니터] [송신] !GET@dhtTEMP#               [B 모니터] [수신] !GET@dhtTEMP# (from 116, RSSI -40)
 *                       [수신] !dhtTEMP@24.5# (RSSI -41)              [송신] !dhtTEMP@24.5#
 *                       SENSOR : dhtTEMP
 *                       VALUE  : 24.5 C
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 프레임 문자, 센서명
 * 원본 대비: 자체 제작
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // B 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '!'      // 과제 13주 시작문자
#define FRAME_SEP   '@'      // 구분자
#define FRAME_END   '#'      // 종료문자
const unsigned long REPLY_TIMEOUT = 3000;  // 응답 대기(ms)
const int MAX_RETRY = 1;     // 재전송 횟수
String NAME_TEMP     = "dhtTEMP";
String NAME_HUMI     = "dhtHUMI";
String NAME_TEMPHUMI = "dhtTEMPHUMI";
String NAME_TMP36    = "tmp36TEMP";
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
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
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// ===== A측 요청/타임아웃 도우미 =====
String lastRequest = "";         // 마지막으로 보낸 요청 (재전송용)
unsigned long reqTime = 0;       // 요청 보낸 시각
bool waitingReply = false;       // 응답 기다리는 중?
int retryLeft = 0;               // 남은 재전송 횟수

// 사용자 입력 → 요청 프레임: "temp" → "@GET#TEMP!", "GET TEMP" → "@GET#TEMP!"
//   '@' 또는 '!'로 시작하면 직접 쓴 프레임으로 보고 그대로 보냄
String makeRequest(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return "";
  if (cmd.charAt(0) == FRAME_START || cmd.charAt(0) == '!') return cmd;
  cmd.toUpperCase();
  if (cmd.startsWith("GET ")) {
    cmd = cmd.substring(4);
    cmd.trim();
  }
  return makeFrame("GET", cmd);
}

// 요청 송신 + 타임아웃 측정 시작
void sendRequest(String req) {
  lastRequest = req;
  loraSend(PEER_ADDRESS, req);
  reqTime = millis();
  waitingReply = true;
  retryLeft = MAX_RETRY;
}

// 타임아웃 검사 (loop에서 매번 호출): REPLY_TIMEOUT 동안 응답 없으면 재전송/포기
void checkTimeout() {
  if (!waitingReply) return;
  if (millis() - reqTime < REPLY_TIMEOUT) return;
  if (retryLeft > 0) {
    retryLeft--;
    Serial.println("[타임아웃] 재전송: " + lastRequest);
    loraSend(PEER_ADDRESS, lastRequest);
    reqTime = millis();
  } else {
    Serial.println("[타임아웃] 응답 없음 → B 전원·주소·NETWORK_ID·배선(TX/RX 교차) 확인");
    waitingReply = false;
  }
}
// ===== A측 도우미 끝 =====

// 입력 → 과제 13주 요청 프레임 ('!'로 시작하면 그대로)
String makeRequest13(String cmd) {
  cmd.trim();
  if (cmd.charAt(0) == FRAME_START) return cmd;
  if (cmd.equalsIgnoreCase("T"))   cmd = NAME_TEMP;
  if (cmd.equalsIgnoreCase("H"))   cmd = NAME_HUMI;
  if (cmd.equalsIgnoreCase("TH"))  cmd = NAME_TEMPHUMI;
  if (cmd.equalsIgnoreCase("TMP")) cmd = NAME_TMP36;
  return makeFrame("GET", cmd);
}

// 응답 해석: 과제 LCD 표시 형식으로 출력
void processReply(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  waitingReply = false;
  if (!parseFrame(rx)) {
    Serial.println("=> (프레임 아님) " + rx);
    return;
  }
  String unit = "";
  if (frameCmd.equalsIgnoreCase(NAME_TEMP) || frameCmd.equalsIgnoreCase(NAME_TMP36)) unit = " C";
  if (frameCmd.equalsIgnoreCase(NAME_HUMI)) unit = " %";
  if (frameCmd.equalsIgnoreCase(NAME_TEMPHUMI)) unit = "  (온도C,습도%)";
  Serial.println("SENSOR : " + frameCmd);
  Serial.println("VALUE  : " + frameVal + unit);
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("L05_05 A: !GET@dhtTEMP# / T / H / TH / TMP 입력");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      sendRequest(makeRequest13(cmd));
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) processReply(rx);
  checkTimeout();
}
