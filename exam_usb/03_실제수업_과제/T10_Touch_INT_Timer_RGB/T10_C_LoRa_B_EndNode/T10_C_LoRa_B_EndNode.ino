/*
 * ==================================================================
 * 코드명   : T10_C_LoRa_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 10주를 MQTT 대신 LoRa로 (B 엔드노드 = 터치+RGB+타이머 NodeMCU)
 * 구현 기능: 원 과제 동작 그대로(터치 CHANGE 인터럽트, 0.2초 Ticker, 1초마다 RED→GREEN→BLUE→꺼짐, 떼면 즉시 꺼짐).
 *            색이 바뀔 때마다 A(116)로 @COLOR#<색>! 전송, 뗄 때 @COLOR#RELEASE! 전송 (MQTT Text Log 대체).
 *            A가 STATUS 를 보내면 현재 상태 회신.
 * 장/주차  : 14장 LoRa + 8·9장 인터럽트 / 과제 10주
 * 출처     : survey/TASKS.md 10.png, original_code/CH09/CH09-07_MQTTPIRTicker_lec.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: T10_C_LoRa_A_Gateway)
 * 라이브러리: SoftwareSerial, Ticker (모두 코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2) / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (출력만)
 * 입력 예시: 터치 유지 2.5초 → 뗌
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *                                         터치 시작 → LED : RED
 *   [수신] @COLOR#RED! → [Text Log] RED   [송신] @COLOR#RED!
 *   [Text Log] GREEN                      LED : GREEN / [송신] @COLOR#GREEN!
 *   [Text Log] BLUE                       LED : BLUE  / [송신] @COLOR#BLUE!
 *   [Text Log] 꺼짐(터치 해제)            터치 해제 → [송신] @COLOR#RELEASE!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, TOUCH_ACTIVE_LOW, TIMER_MS, TICKS_PER_STEP, colorOrder
 * 원본 대비: 과제 원문의 MQTT 발행 → LoRa 전송으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : loraSend()의 300ms 대기 동안에도 LED 끄기는 ISR에서 즉시 처리됨
 * ==================================================================
 */

#include <Ticker.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = 2; // D4
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean TOUCH_ACTIVE_LOW = true;
const int TIMER_MS = 200;
const int TICKS_PER_STEP = 5;
const boolean START_IMMEDIATE = true;
#define ORDER_LEN 4
int colorOrder[ORDER_LEN] = {1, 2, 3, 0}; // RED → GREEN → BLUE → 꺼짐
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

Ticker timer2;
String color[] = {"꺼짐", "RED", "GREEN", "BLUE", "WHITE"};
String colorCode[] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"}; // LoRa 전송용(ASCII)

volatile boolean touchActive = false;
volatile boolean touchStart = false;
volatile boolean touchEnd = false;
volatile boolean colorChanged = false;
volatile int intCount = 0;
volatile int stepIdx = 0;

// 하드웨어 인터럽트 ISR (CHANGE)
void IRAM_ATTR touchChange() {
  boolean level = digitalRead(touchSensorPin);
  boolean touched = TOUCH_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
  if (touched && !touchActive) {
    touchActive = true;
    intCount = 0;
    stepIdx = START_IMMEDIATE ? 0 : ORDER_LEN - 1;
    if (START_IMMEDIATE) colorChanged = true;
    touchStart = true;
  } else if (!touched && touchActive) {
    touchActive = false;
    digitalWrite(rLedPin, LOW);
    digitalWrite(gLedPin, LOW);
    digitalWrite(bLedPin, LOW);
    touchEnd = true;
  }
}

// 타이머 ISR (0.2초)
void IRAM_ATTR timerISR() {
  if (!touchActive) return;
  intCount++;
  if (intCount >= TICKS_PER_STEP) {
    intCount = 0;
    stepIdx = (stepIdx + 1) % ORDER_LEN;
    colorChanged = true;
  }
}

// RGB LED 색 표시 (0:꺼짐, 1:RED, 2:GREEN, 3:BLUE, 4:WHITE)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  pinMode(touchSensorPin, INPUT);
  loraSetup(); // 주소 115
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchChange, CHANGE);
}

void loop() {
  // A 요청 (STATUS)
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.equalsIgnoreCase("STATUS")) {
      loraSend(PEER_ADDRESS, touchActive ? "@COLOR#" + colorCode[colorOrder[stepIdx]] + "!" : String("@COLOR#RELEASE!"));
    } else {
      loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
    }
  }

  if (touchStart) {
    touchStart = false;
    timer2.attach_ms(TIMER_MS, timerISR);
    Serial.println("터치 시작 → 타이머(" + String(TIMER_MS) + "ms) 시작");
  }
  if (colorChanged) {
    colorChanged = false;
    if (touchActive) {
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("LED : " + color[c]);
      loraSend(PEER_ADDRESS, "@COLOR#" + colorCode[c] + "!");
    }
  }
  if (touchEnd) {
    touchEnd = false;
    timer2.detach();
    RGBLED_Display(0);
    Serial.println("터치 해제 → LED 꺼짐");
    loraSend(PEER_ADDRESS, "@COLOR#RELEASE!");
  }
}
