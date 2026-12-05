/*
 * ==================================================================
 * 코드명   : L07_02_TickerSend_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 9-1/9-5 Ticker + 실험 14-3 LoRa 구조 결합)
 * 구현 기능: Ticker 타이머로 SEND_SEC초마다 "@CNT#번호,가변저항값!" 을 게이트웨이(116)로 주기 송신
 *            Ticker 콜백은 플래그만 세팅 → loop에서 센서 읽고 LoRa 송신
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 10주·13주
 * 출처     : original_code/CH09/CH09-05_RGBTicker100ms_book.txt (Ticker timer2, attach_ms, IRAM_ATTR 콜백),
 *            original_code/CH09/CH09-02_PIRTicker10s_book.txt (attach(초), detach), original_code/CH14/
 * 준비 부품: NodeMCU 1, RYLR896 1, (선택) 가변저항 10kΩ 1
 * 라이브러리: SoftwareSerial, Ticker (둘 다 코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            가변저항 양끝-3V3/GND, 가운데-A0 (SEND_SENSOR false면 불필요)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (입력 없음 — 자동 주기 송신)
 * 예상 출력:
 *   [B 모니터]                          [A 모니터]
 *   LoRa Ready !!                        LoRa Ready !!
 *   Ticker 시작: 5초마다 송신
 *   [송신] @CNT#1,512!                   [수신] @CNT#1,512!  번호=1 값=512
 *                                        간격 = 첫 수신 / RSSI -40 dBm, SNR 11
 *   [송신] @CNT#2,530!                   [수신] @CNT#2,530!  번호=2 값=530
 *                                        간격 = 5.01초 / RSSI -41 dBm, SNR 12
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 송신 주기(SEND_SEC), 센서 포함 여부
 * 원본 대비: 교재 Ticker 콜백은 변수만 바꿈(실험 9-5) → 같은 방식으로 콜백에서 플래그만 세팅.
 *            (실험 9-2처럼 콜백에서 Serial 출력하지 않음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const float SEND_SEC = 5;          // 송신 주기(초). LoRa 1회 송신 ≈ 0.3~0.5초 → 2초 이상 권장
#define SEND_SENSOR  true          // true: 가변저항(A0) 값도 함께 전송 / false: 번호만 "@CNT#번호!"
#define SENSOR_PIN   A0            // 아날로그 센서 핀 (가변저항/TMP36/조도)

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <Ticker.h>          // Ticker 라이브러리 삽입 (교재는 "Ticker.h")
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

Ticker timer2;                       // Ticker 객체 생성 (교재 이름 그대로)
volatile boolean sendFlag = false;   // 송신할 때가 되었음을 loop에 알리는 플래그
int sendCount = 0;                   // 송신 번호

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

// [자체] 프레임 만들기: makeFrame("CNT", "1,512") → "@CNT#1,512!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// Ticker 콜백 (타이머 인터럽트 처리 함수) — 플래그만 세팅, 송신은 loop에서
void IRAM_ATTR sendTick() {
  sendFlag = true;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  timer2.attach(SEND_SEC, sendTick);   // SEND_SEC초마다 sendTick 호출 (ms 단위는 attach_ms)
  Serial.println("Ticker 시작: " + String(SEND_SEC) + "초마다 송신");
}

void loop() {
  // 1) 주기 송신
  if (sendFlag) {
    sendFlag = false;
    sendCount++;
    String val = String(sendCount);
    if (SEND_SENSOR) val += "," + String(analogRead(SENSOR_PIN));  // 0~1023
    loraSend(PEER_ADDRESS, makeFrame("CNT", val));
  }

  // 2) 게이트웨이가 보낸 것이 있으면 출력 (이 쌍에서는 A가 보내지 않음 — 확장용)
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  }
}
