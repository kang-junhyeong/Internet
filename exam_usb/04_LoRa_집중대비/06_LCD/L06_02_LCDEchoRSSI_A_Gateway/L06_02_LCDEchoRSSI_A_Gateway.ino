/*
 * ==================================================================
 * 코드명   : L06_02_LCDEchoRSSI_A_Gateway
 * 분류     : [자체] LoRa 에코 + 신호세기(RSSI) 측정 (게이트웨이 측)
 * 구현 기능: 게이트웨이(A, 주소 116). 시리얼 모니터에 친 메시지를 엔드노드(115)로 보내면
 *            B가 LCD에 메시지와 RSSI/SNR을 표시하고 "@ECHO#RSSI,SNR,메시지!" 로 되돌려 보냄.
 *            A는 되돌아온 메시지가 보낸 것과 같은지, 왕복 시간(ms), 양쪽 RSSI를 출력.
 *            (거리·배치에 따른 통신 품질 확인용 — 시험장 통신 점검에도 사용)
 * 장/주차  : 14장 LoRa + 10장 I2C LCD / 13주·14주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt, LORA_PROTOCOL.md §1(+RCV 형식)·§3
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: L06_02_LCDEchoRSSI_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치      | NodeMCU 핀   |
 *            | LoRa TXD  | D6 (GPIO12)  |
 *            | LoRa RXD  | D5 (GPIO14)  |
 *            | LoRa VDD  | 3V3          |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hello  /  test 123
 * 예상 출력:
 *   [A 모니터]                                  [B 모니터]                          [B LCD]
 *   > hello                                     [수신] hello (보낸 주소 116, RSSI -45)  |hello           |
 *   [송신] hello                                [송신] @ECHO#-45,11,hello!          |RSSI:-45 SNR:11 |
 *   [수신] @ECHO#-45,11,hello! (RSSI -44)
 *   에코 일치: hello
 *   왕복 시간: 1180 ms / B가 받은 RSSI -45 SNR 11 / A가 받은 RSSI -44 SNR 10
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORKID, 응답 대기 시간
 * 원본 대비: 원본 없음 (자체 제작). RSSI/SNR은 +RCV 의 4·5번째 필드 (공통 블록 rxRSSI, rxSNR)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // 응답 대기 시간(ms)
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

String lastCmd = "";          // 마지막으로 보낸 메시지
boolean waitingAck = false;   // 응답 기다리는 중인지
unsigned long sendTime = 0;   // 보낸 시각(millis) — 왕복 시간 계산
int retryCount = 0;           // 재전송 횟수

// 메시지 전송 + 응답 대기 시작
void sendCommand(String cmd) {
  lastCmd = cmd;
  retryCount = 0;
  sendTime = millis();        // loraSend 안의 delay(300) 전 시각부터 측정
  loraSend(PEER_ADDRESS, cmd);
  waitingAck = true;
}

// 응답이 ACK_TIMEOUT 안에 안 오면 1회 재전송, 그래도 없으면 실패 출력
void checkTimeout() {
  if (waitingAck && millis() - sendTime > ACK_TIMEOUT) {
    if (retryCount < 1) {
      retryCount++;
      Serial.println("[타임아웃] 응답 없음 → 1회 재전송");
      sendTime = millis();
      loraSend(PEER_ADDRESS, lastCmd);
    } else {
      Serial.println("[실패] 응답 없음 — B 전원/주소/NETWORKID/배선 확인");
      waitingAck = false;
    }
  }
}

// "@ECHO#RSSI,SNR,메시지!" 해석 (메시지에 콤마가 있어도 앞의 두 콤마만 사용)
void processRx(String rx) {
  unsigned long rtt = millis() - sendTime;   // 왕복 시간
  boolean wasWaiting = waitingAck;
  waitingAck = false;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("@ECHO#") && rx.endsWith("!")) {
    String body = rx.substring(6, rx.length() - 1);
    int c1 = body.indexOf(',');
    int c2 = body.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) return;
    String bRSSI = body.substring(0, c1);
    String bSNR  = body.substring(c1 + 1, c2);
    String msg   = body.substring(c2 + 1);
    if (msg == lastCmd) Serial.println("에코 일치: " + msg);
    else                Serial.println("에코 불일치! 보낸 것: " + lastCmd + " / 받은 것: " + msg);
    String line = "";
    if (wasWaiting) line = "왕복 시간: " + String(rtt) + " ms / ";
    Serial.println(line + "B가 받은 RSSI " + bRSSI + " SNR " + bSNR +
                   " / A가 받은 RSSI " + String(rxRSSI) + " SNR " + String(rxSNR));
  }
}

void setup() {
  Serial.begin(115200);
  loraSetup();            // LoRa 모듈 설정 (주소 116)
  Serial.println("=== LoRa 에코 + RSSI (A 게이트웨이) — 아무 문자열이나 입력 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      sendCommand(cmd);
    }
  }
  checkTimeout();
}
