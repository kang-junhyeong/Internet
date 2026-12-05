/*
 * ==================================================================
 * 코드명   : L07_02_TickerSend_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 14-3 게이트웨이 구조 기반)
 * 구현 기능: 엔드노드(115)가 Ticker로 주기 송신하는 "@CNT#번호,값!" 수신 →
 *            번호·센서값, 이전 수신과의 간격(초), RSSI/SNR, 누락 개수 출력
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 10주·13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, 수신 구조)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (시리얼) stat → 지금까지 수신 통계
 * 예상 출력:
 *   [B 모니터]                          [A 모니터]
 *   [송신] @CNT#1,512!                   [수신] @CNT#1,512!  번호=1 값=512
 *                                        간격 = 첫 수신 / RSSI -40 dBm, SNR 11
 *   [송신] @CNT#2,530!                   [수신] @CNT#2,530!  번호=2 값=530
 *                                        간격 = 5.01초 / RSSI -41 dBm, SNR 12
 *   (3번 손실)                          [수신] @CNT#4,529!  번호=4 값=529
 *   [송신] @CNT#4,529!                   간격 = 10.02초 / RSSI -40 dBm, SNR 11  ※ 누락 1개
 *                                        > stat → 수신 3개, 누락 1개
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소
 * 원본 대비: 교수님 세 콤마 파싱 대신 loraReceive() (데이터 "1,512"에 콤마가 있으므로 필수)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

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
unsigned long lastRxTime = 0;   // 이전 수신 시각(ms). 0이면 아직 수신 없음
int lastNum = 0;                // 이전 번호
int rxTotal = 0;                // 받은 개수
int lostTotal = 0;              // 누락 개수 (번호가 건너뛴 만큼)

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

// [자체] 프레임 해석: "@CNT#1,512!" → frameCmd="CNT", frameVal="1,512"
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

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("엔드노드 주기 송신 대기 중... (stat 입력 시 통계)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0 && parseFrame(rx) && frameCmd == "CNT") {
    unsigned long now = millis();
    // 값 분리: "번호,센서값" 또는 "번호"
    int comma = frameVal.indexOf(',');
    int num = (comma >= 0) ? frameVal.substring(0, comma).toInt() : frameVal.toInt();
    String sensor = (comma >= 0) ? frameVal.substring(comma + 1) : "-";

    Serial.println("[수신] " + rx + "  번호=" + String(num) + " 값=" + sensor);
    String gapText = (lastRxTime == 0) ? "첫 수신" : String((now - lastRxTime) / 1000.0, 2) + "초";
    String line = "        간격 = " + gapText + " / RSSI " + String(rxRSSI) + " dBm, SNR " + String(rxSNR);
    if (lastNum > 0 && num > lastNum + 1) {       // 번호가 건너뛰면 그 사이는 손실
      lostTotal += num - lastNum - 1;
      line += "  ※ 누락 " + String(num - lastNum - 1) + "개";
    }
    Serial.println(line);
    lastRxTime = now;
    lastNum = num;
    rxTotal++;
  }

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "stat") {
      Serial.println("통계: 수신 " + String(rxTotal) + "개, 누락 " + String(lostTotal) + "개, 마지막 RSSI " + String(rxRSSI));
    }
  }
}
