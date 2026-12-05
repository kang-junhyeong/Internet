/*
 * ==================================================================
 * 코드명   : S09_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET09 문제1 B 보드 [예상]
 * 구현 기능: (A→B) "@TOUCH#n!" 수신 → RGB LED 색 = n % 5 (0 OFF, 1 RED, 2 GREEN, 3 BLUE, 4 WHITE) → "@RGB#색!" 회신
 *            (B→A) 가변저항(A0)을 100ms마다 읽어, 마지막 송신값과 30 이상 차이 나고 0.5초 지났으면 "@POT#값!" 송신
 *            두 방향이 동시에(어느 쪽 이벤트든 언제든) 동작
 * 장/주차  : 6장 아날로그 입력(6주) + 4장 RGB LED(4주) + 14장 LoRa(13주)
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4·§5("LoRa 단독 결합": RGB D1/D2/D3, A0), 교재 4장 RGB, 6장 analogRead
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 가변저항 1   (상대 보드: S09_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), 공통(긴 다리)-GND
 *            가변저항 가운데-A0, 양끝-3V3/GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : A→B "@TOUCH#3!"  /  B→A "@RGB#BLUE!", "@POT#512!"
 * 입력 예시/예상 출력:
 *   [B 모니터 115]
 *   [수신] @TOUCH#1! (RSSI -40) → RGB RED
 *   [송신] @RGB#RED!
 *   POT 512 (변화 감지)
 *   [송신] @POT#512!
 *   [수신] @TOUCH#0! → RGB OFF  (A에서 RESET)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, RGB 핀, COMMON_ANODE, POT_STEP, 색 순서
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define RED_PIN   D1         // RGB 빨강 (GPIO5)
#define GREEN_PIN D2         // RGB 초록 (GPIO4)
#define BLUE_PIN  D3         // RGB 파랑 (GPIO0)
#define COMMON_ANODE false   // 애노드 공통 RGB면 true
#define POT_PIN   A0
const int POT_STEP = 30;                  // 이만큼 변해야 송신
const unsigned long POT_READ_MS = 100;    // 가변저항 읽기 주기
const unsigned long POT_SEND_GAP = 500;   // 최소 송신 간격 (LoRa 혼잡 방지)
#define NUM_COLORS 5
String colorName[NUM_COLORS] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};
int colorR[NUM_COLORS] = {0, 1, 0, 0, 1};
int colorG[NUM_COLORS] = {0, 0, 1, 0, 1};
int colorB[NUM_COLORS] = {0, 0, 0, 1, 1};
// ===== [수정 구간 끝] =====

#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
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

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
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
// ===== LoRa 공통 코드 블록 끝 =====

int lastPotSent = -1000;     // 마지막으로 보낸 가변저항 값 (처음엔 무조건 송신)
unsigned long lastPotRead = 0;
unsigned long lastPotSend = 0;

// RGB LED 켜기/끄기 (1 = 켜기) — 교재 함수명
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("B 준비: A 터치 → RGB 변경 / 가변저항 → A LED 밝기");
}

void loop() {
  // 1) A에서 온 TOUCH 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 가변저항 변화 감지 → A로 송신
  if (millis() - lastPotRead >= POT_READ_MS) {
    lastPotRead = millis();
    int v = analogRead(POT_PIN);                   // 0~1023
    if (abs(v - lastPotSent) >= POT_STEP && millis() - lastPotSend >= POT_SEND_GAP) {
      lastPotSent = v;
      lastPotSend = millis();
      Serial.println("POT " + String(v) + " (변화 감지)");
      loraSend(PEER_ADDRESS, makeFrame("POT", String(v)));
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// A 프레임: TOUCH n → 색 = n % NUM_COLORS
void processRx(String rx) {
  Serial.print("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx) || frameCmd != "TOUCH") { Serial.println(" → 무시"); return; }
  int n = frameVal.toInt();
  int c = n % NUM_COLORS;
  if (c < 0) c = 0;
  RGBLED_Display(colorR[c], colorG[c], colorB[c]);
  Serial.println(" → RGB " + colorName[c]);
  loraSend(PEER_ADDRESS, makeFrame("RGB", colorName[c]));
}
// ===== [명령 처리 끝] =====
