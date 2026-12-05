/*
 * ==================================================================
 * 코드명   : L04_03_RGBSequence_A_Gateway
 * 분류     : [자체] 과제 4주(2) "Up/Down RGB 순차 제어"를 MQTT 대신 LoRa로 (게이트웨이 측)
 * 구현 기능: 게이트웨이(A, 주소 116). 시리얼 모니터 입력을 엔드노드(115)로 전송.
 *            UP   : 끄기→빨강→초록→파랑→백색→끄기… 한 칸 앞으로
 *            DOWN : 한 칸 뒤로 (끄기←빨강←초록←파랑←백색)
 *            AUTO : 1초마다 자동 UP / AUTO DOWN : 1초마다 자동 DOWN / STOP : 자동 정지
 *            STATUS : 현재 색 묻기
 *            B 응답 @COLOR#RED! 를 "현재 색: RED"로 표시 (과제의 Text Log 역할)
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 과제 4주·14주
 * 출처     : survey/TASKS.md 4.png, original_code/CH04/CH04-04_RGBSequence_lec.txt,
 *            CH14/CH14-06_RxBiDirection_book.txt, LORA_PROTOCOL.md §3
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: L04_03_RGBSequence_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치      | NodeMCU 핀   |
 *            | LoRa TXD  | D6 (GPIO12)  |
 *            | LoRa RXD  | D5 (GPIO14)  |
 *            | LoRa VDD  | 3V3          |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: UP / up / DOWN / AUTO / AUTO DOWN / STOP / STATUS
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > UP                                    [수신] UP (보낸 주소 116, RSSI -41)
 *   [송신] UP                               빨간색 LED ON
 *   [수신] @COLOR#RED! (RSSI -40)           [송신] @COLOR#RED!
 *   현재 색: RED
 *   > DOWN                                  [수신] DOWN …
 *   [송신] DOWN                             LED 끄기
 *   [수신] @COLOR#OFF! (RSSI -40)           [송신] @COLOR#OFF!
 *   현재 색: OFF
 *   > AUTO                                  [수신] AUTO … / 자동 순환 시작(UP)
 *   [송신] AUTO                             [송신] @ACK#AUTO!
 *   [수신] @ACK#AUTO! (RSSI -40)            빨간색 LED ON (1초 뒤) 초록색 LED ON (1초 뒤) …
 *   결과: 성공 → AUTO
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORKID, 응답 대기 시간
 * 원본 대비: 과제 4주의 MQTT 앱 입력을 시리얼+LoRa로 대체 (교재·강의 원본 코드 없음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: UP/DOWN은 상대 이동 명령이라 응답만 유실된 경우 재전송하면 B가 두 칸 이동함
 *            → UP/DOWN은 자동 재전송하지 않고 STATUS로 확인하도록 안내 (나머지 명령은 기존대로 1회 재전송)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // 응답 대기 시간(ms) — 넘으면 1회 재전송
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

String lastCmd = "";          // 마지막으로 보낸 명령 (재전송용)
boolean waitingAck = false;   // 응답 기다리는 중인지
unsigned long sendTime = 0;   // 명령을 보낸 시각(millis)
int retryCount = 0;           // 재전송 횟수

// 사용법 출력
void printHelp() {
  Serial.println("=== RGB 순차 제어 (A 게이트웨이) ===");
  Serial.println("UP / DOWN : 한 칸 이동 (끄기→빨강→초록→파랑→백색)");
  Serial.println("AUTO / AUTO DOWN : 1초 자동 순환,  STOP : 정지,  STATUS : 현재 색");
}

// 명령 전송 + 응답 대기 시작
void sendCommand(String cmd) {
  lastCmd = cmd;
  retryCount = 0;
  loraSend(PEER_ADDRESS, cmd);
  waitingAck = true;
  sendTime = millis();
}

// 응답이 ACK_TIMEOUT 안에 안 오면 1회 재전송, 그래도 없으면 실패 출력
void checkTimeout() {
  if (waitingAck && millis() - sendTime > ACK_TIMEOUT) {
    // UP/DOWN은 재전송하면 B가 이미 받은 경우 두 번 이동 → 재전송 생략
    if (lastCmd.equalsIgnoreCase("UP") || lastCmd.equalsIgnoreCase("DOWN")) {
      Serial.println("[타임아웃] 응답 없음 — UP/DOWN은 중복 이동 방지로 재전송 안 함 → STATUS 입력해 현재 색 확인");
      waitingAck = false;
    } else if (retryCount < 1) {
      retryCount++;
      Serial.println("[타임아웃] 응답 없음 → 1회 재전송");
      loraSend(PEER_ADDRESS, lastCmd);
      sendTime = millis();
    } else {
      Serial.println("[실패] 응답 없음 — B 전원/주소/NETWORKID/배선 확인");
      waitingAck = false;
    }
  }
}

// B 응답 해석: @COLOR#색! → 현재 색 표시, @ACK#..! 성공, @ERR#..! 오류
void processRx(String rx) {
  waitingAck = false;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("@") && rx.endsWith("!") && rx.indexOf('#') > 0) {
    int sep = rx.indexOf('#');
    String name = rx.substring(1, sep);
    String value = rx.substring(sep + 1, rx.length() - 1);
    if (name == "COLOR")    Serial.println("현재 색: " + value);
    else if (name == "ACK") Serial.println("결과: 성공 → " + value);
    else if (name == "ERR") Serial.println("결과: 오류 → " + value);
    else                    Serial.println(name + " : " + value);
  }
}

void setup() {
  Serial.begin(115200);
  loraSetup();            // LoRa 모듈 설정 (주소 116)
  printHelp();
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
