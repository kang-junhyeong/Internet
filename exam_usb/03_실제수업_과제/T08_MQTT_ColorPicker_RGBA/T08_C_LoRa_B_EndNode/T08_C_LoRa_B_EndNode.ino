/*
 * ==================================================================
 * 코드명   : T08_C_LoRa_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 8주(2)를 MQTT 대신 LoRa로 (B 엔드노드 = RGB LED NodeMCU)
 * 구현 기능: A(116)에서 온 "rgba(rrr, ggg, bbb, 1)"(또는 "r,g,b") 파싱 → RGB PWM 출력 → @RGB#r,g,b! 회신.
 *            형식 오류 → @ERR#FORMAT!
 * 장/주차  : 14장 LoRa + 7장 PWM / 과제 8주(2)
 * 출처     : survey/TASKS.md 8.png, original_code/CH07/CH07-06_RGB_RandomColor_lec.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: T08_C_LoRa_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (B 시리얼에서 직접 rgba 입력해도 동작 — 단독 테스트용)
 * 입력 예시: (A에서) rgba(0, 255, 255, 1)
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > rgba(0, 255, 255, 1)                  [수신] rgba(0, 255, 255, 1) (보낸 주소 116, RSSI -40)
 *   [송신] rgba(0, 255, 255, 1)             RGB : 0 255 255
 *   [수신] @RGB#0,255,255! (RSSI -41)       [송신] @RGB#0,255,255!
 *   B LED 색: R=0 G=255 B=255
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, PWM_RANGE, COMMON_ANODE
 * 원본 대비: 과제 원문의 MQTT 구독 → LoRa 수신으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const int PWM_RANGE = 255;          // 255 또는 1023
const boolean COMMON_ANODE = false;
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

int rValue, gValue, bValue;

// "rgba(rrr, ggg, bbb, 1)" / "r,g,b" → rValue/gValue/bValue
boolean parseRGBA(String s) {
  s.trim();
  int open = s.indexOf('(');
  int close = s.indexOf(')');
  String inner;
  if (open >= 0 && close > open) inner = s.substring(open + 1, close);
  else if (open < 0) inner = s;
  else return false;
  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1);
  String rs = inner.substring(0, c1);
  String gs = inner.substring(c1 + 1, c2);
  String bs = (c3 > 0) ? inner.substring(c2 + 1, c3) : inner.substring(c2 + 1);
  rs.trim(); gs.trim(); bs.trim();
  if (rs.length() == 0 || gs.length() == 0 || bs.length() == 0) return false;
  rValue = constrain(rs.toInt(), 0, 255);
  gValue = constrain(gs.toInt(), 0, 255);
  bValue = constrain(bs.toInt(), 0, 255);
  return true;
}

// 0~255 값을 PWM 출력
void writeRGB(int r, int g, int b) {
  r = map(r, 0, 255, 0, PWM_RANGE);
  g = map(g, 0, 255, 0, PWM_RANGE);
  b = map(b, 0, 255, 0, PWM_RANGE);
  if (COMMON_ANODE) { r = PWM_RANGE - r; g = PWM_RANGE - g; b = PWM_RANGE - b; }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}

// ===== [시험 수정 구간: 명령 처리] =====
// 색 문자열 처리 (reply=true 면 A로 회신)
void processColor(String s, boolean reply) {
  if (parseRGBA(s)) {
    writeRGB(rValue, gValue, bValue);
    Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue));
    if (reply) loraSend(PEER_ADDRESS, "@RGB#" + String(rValue) + "," + String(gValue) + "," + String(bValue) + "!");
  } else {
    Serial.println("형식 오류");
    if (reply) loraSend(PEER_ADDRESS, "@ERR#FORMAT!");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(PWM_RANGE);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writeRGB(0, 0, 0);
  loraSetup(); // 주소 115
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    processColor(rx, true);
  }
  if (Serial.available()) {          // 단독 테스트: B 시리얼에서 직접 입력
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() > 0) processColor(in, false);
  }
}
