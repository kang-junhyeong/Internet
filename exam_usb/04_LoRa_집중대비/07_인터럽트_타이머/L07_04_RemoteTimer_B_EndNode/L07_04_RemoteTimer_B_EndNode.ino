/*
 * ==================================================================
 * 코드명   : L07_04_RemoteTimer_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 9-1/9-2 Ticker attach·detach + 실험 14-3 엔드노드 구조)
 * 구현 기능: Ticker로 PERIOD초마다 온보드 LED 토글 + "@TICK#번호,주기!" 를 게이트웨이(116)로 송신
 *            게이트웨이 명령 처리: @PERIOD#n! → 주기 변경(detach 후 attach), @STOP#0! → detach,
 *            @START#0! → 현재 주기로 attach. 처리 후 @ACK#...! 회신, 범위 밖이면 @ERR#PERIOD!
 * 장/주차  : 9장 타이머 인터럽트 + 14장 LoRa / 10주·13주
 * 출처     : original_code/CH09/CH09-02_PIRTicker10s_book.txt (timer2.attach(1, ...), timer2.detach()),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial, Ticker (코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (상대 보드에서) PERIOD 5 / STOP / START
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *   [수신] @TICK#1,3!  간격 첫 수신         [송신] @TICK#1,3!
 *   > PERIOD 5
 *   [송신] @PERIOD#5!                      [수신] @PERIOD#5! (RSSI -40)
 *                                         Ticker 주기 변경 → 5초
 *   [수신] @ACK#PERIOD=5!  → 확인됨         [송신] @ACK#PERIOD=5!
 *   > STOP                                [수신] @STOP#0! → Ticker 정지 (detach)
 *   [수신] @ACK#STOP!  → 확인됨             [송신] @ACK#STOP!
 *   > PERIOD 1                            [송신] @ERR#PERIOD!  (최소 2초)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 시작 주기, 최소/최대 주기, TICK 보고 여부
 * 원본 대비: 교재 Ticker 콜백에서 Serial 출력(실험 9-2) → 여기서는 콜백은 플래그만
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

int tickPeriod = 3;                 // 시작 주기(초)
const int MIN_PERIOD = 2;           // 최소 주기(초) — LoRa 송신 시간(≈0.5초) + 명령 받을 여유
const int MAX_PERIOD = 3600;        // 최대 주기(초)
#define TICK_REPORT  true           // true: 매 틱마다 @TICK 송신 / false: LED만 토글

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <Ticker.h>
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
Ticker timer2;                      // Ticker 객체 (교재 이름)
volatile boolean tickFlag = false;  // 틱 발생 플래그
boolean running = false;            // Ticker 동작 중인지
int tickCount = 0;
boolean ledOn = false;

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

// Ticker 콜백 — 플래그만 세팅
void IRAM_ATTR onTick() {
  tickFlag = true;
}

// Ticker 시작 (이미 동작 중이면 detach 후 새 주기로 attach)
void startTicker(int sec) {
  timer2.detach();
  timer2.attach(sec, onTick);   // sec초마다 onTick
  running = true;
}

// Ticker 정지
void stopTicker() {
  timer2.detach();              // 타이머 종료 (교재 함수)
  running = false;
  tickFlag = false;
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);   // 온보드 LED 끄기(부논리)
  startTicker(tickPeriod);
  Serial.println("Ticker 시작: " + String(tickPeriod) + "초");
}

void loop() {
  // 1) 틱 처리 (loop에서 LED·송신)
  if (tickFlag) {
    tickFlag = false;
    tickCount++;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? LOW : HIGH);
    if (TICK_REPORT) loraSend(PEER_ADDRESS, makeFrame("TICK", String(tickCount) + "," + String(tickPeriod)));
    else Serial.println("틱 " + String(tickCount));
  }

  // 2) 게이트웨이 명령 처리
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) return;

  // ===== [시험 수정 구간: 명령 처리] =====
  if (frameCmd == "PERIOD") {
    int p = frameVal.toInt();
    if (p < MIN_PERIOD || p > MAX_PERIOD) {
      Serial.println("주기 범위 밖: " + frameVal);
      loraSend(PEER_ADDRESS, makeFrame("ERR", "PERIOD"));
    } else {
      tickPeriod = p;
      startTicker(tickPeriod);
      Serial.println("Ticker 주기 변경 → " + String(tickPeriod) + "초");
      loraSend(PEER_ADDRESS, makeFrame("ACK", "PERIOD=" + String(tickPeriod)));
    }
  } else if (frameCmd == "STOP") {
    stopTicker();
    digitalWrite(LED_BUILTIN, HIGH);
    ledOn = false;
    Serial.println("Ticker 정지 (detach)");
    loraSend(PEER_ADDRESS, makeFrame("ACK", "STOP"));
  } else if (frameCmd == "START") {
    startTicker(tickPeriod);
    Serial.println("Ticker 재시작 → " + String(tickPeriod) + "초");
    loraSend(PEER_ADDRESS, makeFrame("ACK", "START"));
  } else {
    loraSend(PEER_ADDRESS, makeFrame("ERR", "CMD"));
  }
  // ===== [명령 처리 끝] =====
}
