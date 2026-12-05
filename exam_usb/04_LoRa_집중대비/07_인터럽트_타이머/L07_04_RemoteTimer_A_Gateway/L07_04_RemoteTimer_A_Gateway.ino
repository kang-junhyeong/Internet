/*
 * ==================================================================
 * 코드명   : L07_04_RemoteTimer_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 14-3 게이트웨이 구조 + 9장 Ticker 원격 제어)
 * 구현 기능: 시리얼 명령으로 엔드노드(115)의 Ticker 주기를 원격 변경/정지/재시작
 *            PERIOD 5 → "@PERIOD#5!", STOP → "@STOP#0!", START → "@START#0!"
 *            엔드노드가 보내는 "@TICK#번호,주기!" 수신 시 간격 출력, ACK 없으면 3초 후 1회 재전송
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 10주·13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (시리얼 입력 → AT+SEND 구조)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: PERIOD 5  /  STOP  /  START  /  @PERIOD#10! (프레임 직접 입력도 가능)
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *   [수신] @TICK#1,3!  간격 첫 수신         [송신] @TICK#1,3!
 *   [수신] @TICK#2,3!  간격 3.01초          [송신] @TICK#2,3!
 *   > PERIOD 5
 *   [송신] @PERIOD#5!                      [수신] @PERIOD#5! (RSSI -40)
 *                                         Ticker 주기 변경 → 5초
 *   [수신] @ACK#PERIOD=5!  → 확인됨         [송신] @ACK#PERIOD=5!
 *   [수신] @TICK#3,5!  간격 5.02초          [송신] @TICK#3,5!
 *   > STOP
 *   [송신] @STOP#0!                        Ticker 정지 (detach)
 *   [수신] @ACK#STOP!  → 확인됨             [송신] @ACK#STOP!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, ACK 타임아웃
 * 원본 대비: 신규 작성. 송수신 함수는 LORA_PROTOCOL §3 공통 블록
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // ACK 대기 시간(ms). 넘으면 1회 재전송

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";
String pendingFrame = "";        // ACK를 기다리는 프레임 ("" = 대기 없음)
unsigned long pendingTime = 0;   // 보낸 시각
boolean retried = false;         // 재전송 했는지
unsigned long lastTickTime = 0;  // 이전 TICK 수신 시각

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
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
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// 명령 프레임 송신 + ACK 대기 등록
void sendCommand(String frame) {
  loraSend(PEER_ADDRESS, frame);
  pendingFrame = frame;
  pendingTime = millis();
  retried = false;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("명령: PERIOD <초>  /  STOP  /  START  (또는 @PERIOD#5! 직접 입력)");
}

void loop() {
  // 1) 시리얼 명령 → 프레임 변환
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();                       // 소문자로 쳐도 동작
    if (cmd.startsWith("@")) sendCommand(cmd);
    else if (cmd.startsWith("PERIOD ")) sendCommand(makeFrame("PERIOD", cmd.substring(7)));
    else if (cmd == "STOP")  sendCommand(makeFrame("STOP", "0"));
    else if (cmd == "START") sendCommand(makeFrame("START", "0"));
    else if (cmd.length() > 0) Serial.println("알 수 없는 명령: " + cmd);
  }

  // 2) LoRa 수신 처리
  String rx = loraReceive();
  if (rx.length() > 0 && parseFrame(rx)) {
    if (frameCmd == "TICK") {
      unsigned long now = millis();
      String gap = (lastTickTime == 0) ? "첫 수신" : String((now - lastTickTime) / 1000.0, 2) + "초";
      Serial.println("[수신] " + rx + "  간격 " + gap + " (RSSI " + String(rxRSSI) + ")");
      lastTickTime = now;
    } else if (frameCmd == "ACK") {
      Serial.println("[수신] " + rx + "  → 확인됨");
      pendingFrame = "";
      if (frameVal == "STOP") lastTickTime = 0;   // 정지 후 재시작 시 간격 새로 계산
    } else if (frameCmd == "ERR") {
      Serial.println("[수신] " + rx + "  → 엔드노드가 거부 (주기 범위 확인)");
      pendingFrame = "";
    } else {
      Serial.println("[수신] " + rx);
    }
  }

  // 3) ACK 타임아웃 → 1회 재전송 (B가 송신 중일 때 보낸 명령은 놓칠 수 있음)
  if (pendingFrame.length() > 0 && millis() - pendingTime > ACK_TIMEOUT) {
    if (!retried) {
      Serial.println("[타임아웃] 재전송");
      loraSend(PEER_ADDRESS, pendingFrame);
      pendingTime = millis();
      retried = true;
    } else {
      Serial.println("[타임아웃] 응답 없음 → 포기: " + pendingFrame);
      pendingFrame = "";
    }
  }
}
