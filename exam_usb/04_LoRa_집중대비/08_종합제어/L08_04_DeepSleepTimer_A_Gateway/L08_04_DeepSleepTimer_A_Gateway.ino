/*
 * ==================================================================
 * 코드명   : L08_04_DeepSleepTimer_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 15-1 + 실험 14-3 결합의 수신측)
 * 구현 기능: 깊은 수면 센서노드(115)가 보내는 "@DATA#T,H,POT!" 수신 → 온도/습도/POT 출력,
 *            수신 횟수와 "이전 수신 후 경과 시간(초)" 출력 → "@ACK#DATA!" 회신
 * 장/주차  : 15장 수면모드 + 14장 LoRa / 14주·13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (sendData, AT 설정 순서)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (입력 없음) — B가 깨어날 때마다 자동 수신
 * 예상 출력:
 *   [A 모니터]                                      [B 모니터]
 *   LoRa Ready !!                                    깨어난 이유: Deep-Sleep Wake
 *   [수신] @DATA#24.50,40.10,512! (from 115, RSSI -45) [송신] @DATA#24.50,40.10,512! (1회째)
 *   수신 #3, 이전 수신 후 31.2초                        모듈 +OK (송신 접수)
 *   온도 24.50 / 습도 40.10 / POT 512                  [수신] @ACK#DATA! → 게이트웨이 확인 완료
 *   [송신] @ACK#DATA!                                 30초 동안 깊은 수면 ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, ACK 문자열
 * 원본 대비: 신규 작성. 경과 시간 = 30초 수면 + 깨어나 측정·설정 시간(약 3~4초) → 약 33~35초 간격이 정상.
 *            ★ B는 잠든 동안 LoRa를 받을 수 없으므로 A에서 명령을 보내도 소용없음(ACK 회신만 함).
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
unsigned long lastRxTime = 0; // 이전 수신 시각(ms)
int rxCount = 0;             // 수신 횟수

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

// [자체] 프레임 만들기: makeFrame("ACK", "DATA") → "@ACK#DATA!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@DATA#24.5,40.1,512!" → frameCmd="DATA", frameVal="24.5,40.1,512"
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
  Serial.println("깊은 수면 센서노드의 @DATA# 프레임을 기다립니다...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("----------------------------");
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (parseFrame(rx) && frameCmd == "DATA") {
      rxCount++;
      unsigned long now = millis();
      if (rxCount == 1) Serial.println("수신 #1 (첫 수신)");
      else Serial.println("수신 #" + String(rxCount) + ", 이전 수신 후 " + String((now - lastRxTime) / 1000.0, 1) + "초");
      lastRxTime = now;

      // 값 분리: T,H,POT (콤마 2개)
      int c1 = frameVal.indexOf(',');
      int c2 = frameVal.indexOf(',', c1 + 1);
      String t = frameVal.substring(0, c1);
      String h = frameVal.substring(c1 + 1, c2);
      String pot = frameVal.substring(c2 + 1);
      Serial.println("온도 " + t + " / 습도 " + h + " / POT " + pot);
      if (t == "ERR") Serial.println("(엔드노드 DHT22 읽기 실패)");

      // B는 ACK를 기다린 뒤 잠들므로 바로 회신 (B가 3초 안에 못 받으면 1회 재전송)
      loraSend(rxAddress, makeFrame("ACK", "DATA"));
    }
  }
}
