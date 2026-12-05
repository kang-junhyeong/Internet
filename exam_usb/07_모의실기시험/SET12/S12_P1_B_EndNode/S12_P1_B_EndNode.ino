/*
 * ==================================================================
 * 코드명   : S12_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET12 문제1 B 보드(현장 노드) [예상] (고난도 종합)
 * 구현 기능: A(116) 요청 처리 + 이벤트 푸시
 *            "@GET#TEMP|HUMI|ALL|STATE!" → "@TEMP#24.5!" / "@HUMI#40.1!" / "@ALL#24.5,40.1!" / "@STATE#RGB=RED,AUTO=10,TOUCH=3!"
 *            "@RGB#RED!"        → RGB 색 변경 → "@ACK#RGB=RED!"
 *            "@PWM#255,0,128!"  → RGB PWM 혼합색 → "@ACK#PWM=255,0,128!"
 *            "@AUTO#10!"        → 10초마다 "@PUSH#t,h!" 자동 보고 (0=끄기) → "@ACK#AUTO=10!"
 *            터치(FALLING 인터럽트) → 색 순환 OFF→RED→GREEN→BLUE→WHITE→OFF → "@EVT#n,색!" 푸시
 *            오류: 모르는 명령 "@ERR#CMD!", 값 오류 "@ERR#VAL!", 센서 오류 "@ERR#DHT!"
 * 장/주차  : 14장 LoRa + 8장 인터럽트 + 7장 PWM + 6장 DHT22 — 종합
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4·§5("LoRa 단독 결합": RGB D1/D2/D3, 터치 D4, DHT22 D7),
 *            교재 14-3 엔드노드(DHT22), 과제 13주 GET 구조
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(캐소드 공통) + 220Ω 3, 터치스위치 1   (상대: S12_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), 공통-GND
 *            터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW)
 *            DHT22 DATA-D7(GPIO13), VCC-3V3, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (B 모니터는 출력 전용)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 입력 예시/예상 출력:
 *   [B 모니터 115]
 *   [수신] @GET#ALL! (RSSI -40) → 온도 24.5 C, 습도 40.1 % → [송신] @ALL#24.5,40.1!
 *   [수신] @RGB#RED! → RGB RED → [송신] @ACK#RGB=RED!
 *   [수신] @PWM#300,0,0! → 값 오류 → [송신] @ERR#VAL!
 *   (터치) 터치 #1 → RGB GREEN → [송신] @EVT#1,GREEN!
 *   [수신] @AUTO#10! → 자동 보고 10초 → [송신] @ACK#AUTO=10! ... (10초마다) [송신] @PUSH#24.6,40.0!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, COMMON_ANODE, 색 표 / [명령 처리]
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
#define RED_PIN   D1         // GPIO5
#define GREEN_PIN D2         // GPIO4
#define BLUE_PIN  D3         // GPIO0
#define TOUCH_PIN D4         // GPIO2, 터치=LOW
#define DHTPin    D7         // GPIO13
#define DHTType   DHT22
#define COMMON_ANODE false
const unsigned long DEBOUNCE_MS = 200;
#define NUM_COLORS 5
String colorName[NUM_COLORS] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};
int colorR[NUM_COLORS] = {0, 255, 0, 0, 255};
int colorG[NUM_COLORS] = {0, 0, 255, 0, 255};
int colorB[NUM_COLORS] = {0, 0, 0, 255, 255};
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

#include "DHT.h"
DHT dht(DHTPin, DHTType);

volatile boolean touchFlag = false;
volatile unsigned long lastTouchTime = 0;
int touchCount = 0;          // 누적 터치 횟수
int colorIndex = 0;          // 현재 색 번호 (터치 순환 기준)
String curColor = "OFF";     // 현재 색 이름 (PWM 이면 "PWM")
int autoSec = 0;             // 자동 보고 주기(초), 0=끄기
unsigned long lastAuto = 0;

// 터치 ISR: 플래그만
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastTouchTime > DEBOUNCE_MS) {
    lastTouchTime = now;
    touchFlag = true;
  }
}

// RGB PWM 출력 (0~255 → 0~1023). 이름 색도 이 함수로 (digitalWrite 와 섞지 않음)
void RGBLED_PWM(int r, int g, int b) {
  int pr = map(r, 0, 255, 0, 1023);
  int pg = map(g, 0, 255, 0, 1023);
  int pb = map(b, 0, 255, 0, 1023);
  if (COMMON_ANODE) { pr = 1023 - pr; pg = 1023 - pg; pb = 1023 - pb; }
  analogWrite(RED_PIN, pr);
  analogWrite(GREEN_PIN, pg);
  analogWrite(BLUE_PIN, pb);
}

// 색 번호로 표시
void setColorIndex(int i) {
  colorIndex = i;
  curColor = colorName[i];
  RGBLED_PWM(colorR[i], colorG[i], colorB[i]);
}

// 0~255 정수 문자열이면 값, 아니면 -1
int toByteValue(String s) {
  s.trim();
  if (s.length() == 0 || s.length() > 3) return -1;
  for (unsigned int i = 0; i < s.length(); i++) if (!isDigit(s.charAt(i))) return -1;
  int v = s.toInt();
  return (v <= 255) ? v : -1;
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);
  analogWriteRange(1023);
  setColorIndex(0);
  dht.begin();
  delay(200);
  Serial.println();
  loraSetup();
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
  Serial.println("B 노드 준비: A 명령 대기 / 터치 → 색 순환 + 이벤트 푸시");
}

void loop() {
  // 1) A 요청 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 터치 이벤트 → 색 순환 + 푸시
  if (touchFlag) {
    touchFlag = false;
    touchCount++;
    setColorIndex((colorIndex + 1) % NUM_COLORS);
    Serial.println("터치 #" + String(touchCount) + " → RGB " + curColor);
    loraSend(PEER_ADDRESS, makeFrame("EVT", String(touchCount) + "," + curColor));
  }

  // 3) 자동 보고
  if (autoSec > 0 && millis() - lastAuto >= (unsigned long)autoSec * 1000UL) {
    lastAuto = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) loraSend(PEER_ADDRESS, makeFrame("ERR", "DHT"));
    else loraSend(PEER_ADDRESS, makeFrame("PUSH", String(t, 1) + "," + String(h, 1)));
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// A 요청 처리 → 응답 송신
void processRx(String rx) {
  Serial.print("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) { Serial.println(" → 프레임 형식 오류"); loraSend(PEER_ADDRESS, makeFrame("ERR", "FRAME")); return; }

  if (frameCmd == "GET") {
    if (frameVal == "STATE") {
      String st = "RGB=" + curColor + ",AUTO=" + String(autoSec) + ",TOUCH=" + String(touchCount);
      Serial.println(" → 상태 " + st);
      loraSend(PEER_ADDRESS, makeFrame("STATE", st));
      return;
    }
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
      Serial.println(" → DHT22 읽기 실패");
      loraSend(PEER_ADDRESS, makeFrame("ERR", "DHT"));
      return;
    }
    Serial.println(" → 온도 " + String(t, 1) + " C, 습도 " + String(h, 1) + " %");
    if (frameVal == "TEMP")      loraSend(PEER_ADDRESS, makeFrame("TEMP", String(t, 1)));
    else if (frameVal == "HUMI") loraSend(PEER_ADDRESS, makeFrame("HUMI", String(h, 1)));
    else if (frameVal == "ALL")  loraSend(PEER_ADDRESS, makeFrame("ALL", String(t, 1) + "," + String(h, 1)));
    else                         loraSend(PEER_ADDRESS, makeFrame("ERR", "VAL"));
  } else if (frameCmd == "RGB") {
    int found = -1;
    for (int i = 0; i < NUM_COLORS; i++) if (frameVal == colorName[i]) found = i;
    if (found < 0) { Serial.println(" → 모르는 색"); loraSend(PEER_ADDRESS, makeFrame("ERR", "VAL")); return; }
    setColorIndex(found);
    Serial.println(" → RGB " + curColor);
    loraSend(PEER_ADDRESS, makeFrame("ACK", "RGB=" + curColor));
  } else if (frameCmd == "PWM") {
    int c1 = frameVal.indexOf(',');
    int c2 = frameVal.indexOf(',', c1 + 1);
    int r = -1, g = -1, b = -1;
    if (c1 > 0 && c2 > c1 && frameVal.indexOf(',', c2 + 1) < 0) {
      r = toByteValue(frameVal.substring(0, c1));
      g = toByteValue(frameVal.substring(c1 + 1, c2));
      b = toByteValue(frameVal.substring(c2 + 1));
    }
    if (r < 0 || g < 0 || b < 0) { Serial.println(" → 값 오류"); loraSend(PEER_ADDRESS, makeFrame("ERR", "VAL")); return; }
    RGBLED_PWM(r, g, b);
    curColor = "PWM";
    Serial.println(" → RGB PWM " + String(r) + "," + String(g) + "," + String(b));
    loraSend(PEER_ADDRESS, makeFrame("ACK", "PWM=" + String(r) + "," + String(g) + "," + String(b)));
  } else if (frameCmd == "AUTO") {
    bool ok = frameVal.length() > 0;
    for (unsigned int i = 0; i < frameVal.length(); i++) if (!isDigit(frameVal.charAt(i))) ok = false;
    int n = frameVal.toInt();
    if (!ok || n > 600) { Serial.println(" → 값 오류"); loraSend(PEER_ADDRESS, makeFrame("ERR", "VAL")); return; }
    autoSec = n;
    lastAuto = millis();
    Serial.println(" → 자동 보고 " + (n == 0 ? String("끄기") : String(n) + "초"));
    loraSend(PEER_ADDRESS, makeFrame("ACK", "AUTO=" + String(n)));
  } else {
    Serial.println(" → 모르는 명령");
    loraSend(PEER_ADDRESS, makeFrame("ERR", "CMD"));
  }
}
// ===== [명령 처리 끝] =====
