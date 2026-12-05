/*
 * ==================================================================
 * 코드명   : L08_05_DeepSleepExtWake_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 15-2 + 실험 14-3 결합의 수신측)
 * 구현 기능: 외부 깨우기 센서노드(115)의 1회 보고 "@WAKE#T,H,이유!" 수신 → 값·보고 횟수·
 *            이전 보고 후 경과 시간 출력 → "@ACK#WAKE!" 회신
 * 장/주차  : 15장 수면모드 + 14장 LoRa / 14주·13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, AT 설정 순서)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (입력 없음) — B의 터치스위치를 터치했다 뗄 때마다 수신
 * 예상 출력:
 *   [A 모니터]                                       [B 모니터]
 *   LoRa Ready !!                                     깨어난 이유: Deep-Sleep Wake (코드 5 → DS)
 *   [수신] @WAKE#24.50,40.10,DS! (from 115, RSSI -44)  [송신] @WAKE#24.50,40.10,DS! (1회째)
 *   보고 #2, 이전 보고 후 75.4초                        모듈 +OK (송신 접수)
 *   온도 24.50 / 습도 40.10 / 깨어난 이유 DS             [수신] @ACK#WAKE! → 게이트웨이 확인 완료
 *   [송신] @ACK#WAKE!                                  RST 핀이 LOW일 때까지 무기한 수면모드로 ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소
 * 원본 대비: 신규 작성. 깨어난 이유 DS/EXT/PWR 는 참고용(RST로 깨워도 DS로 나올 수 있음).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

String frameCmd = "";        // parseFrame 결과: 명령
String frameVal = "";        // parseFrame 결과: 값
unsigned long lastRxTime = 0; // 이전 보고 시각(ms)
int rxCount = 0;             // 보고 횟수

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
  delay(300);   // 전송 완료 대기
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

// [자체] 프레임 만들기: makeFrame("ACK", "WAKE") → "@ACK#WAKE!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@WAKE#24.5,40.1,DS!" → frameCmd="WAKE", frameVal="24.5,40.1,DS"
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
  Serial.println("외부 깨우기 센서노드의 @WAKE# 보고를 기다립니다...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("----------------------------");
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (parseFrame(rx) && frameCmd == "WAKE") {
      rxCount++;
      unsigned long now = millis();
      if (rxCount == 1) Serial.println("보고 #1 (첫 보고)");
      else Serial.println("보고 #" + String(rxCount) + ", 이전 보고 후 " + String((now - lastRxTime) / 1000.0, 1) + "초");
      lastRxTime = now;

      // 값 분리: T,H,이유 (콤마 2개)
      int c1 = frameVal.indexOf(',');
      int c2 = frameVal.indexOf(',', c1 + 1);
      String t = frameVal.substring(0, c1);
      String h = frameVal.substring(c1 + 1, c2);
      String reason = frameVal.substring(c2 + 1);
      Serial.println("온도 " + t + " / 습도 " + h + " / 깨어난 이유 " + reason);

      loraSend(rxAddress, makeFrame("ACK", "WAKE"));   // B는 ACK 받은 뒤 다시 잠듦
    }
  }
}
