/*
 * ==================================================================
 * 코드명   : T10_X3_LoRaSplit_B_EndNode
 * 분류     : [자체] 과제 10주 응용 — 터치는 A 보드, RGB LED·타이머는 B 보드 (B 측)
 * 구현 기능: A(116)에서 "TOUCH" 수신 → 0.2초 Ticker 시작, 즉시 RED, 1초마다 RED→GREEN→BLUE→꺼짐 순환.
 *            "RELEASE" 수신 → 타이머 정지 + 즉시 꺼짐. REPORT=true 면 색이 바뀔 때마다 @COLOR#..! 를 A로 회신
 *            (기본 false — A의 RELEASE 송신과 충돌 방지).
 * 장/주차  : 14장 LoRa + 9장 타이머 인터럽트 / 과제 10주·14주 응용
 * 출처     : survey/TASKS.md 10.png·14.png, original_code/CH09/CH09-05_RGBTicker100ms_book.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: T10_X3_LoRaSplit_A_Gateway)
 * 라이브러리: SoftwareSerial, Ticker (코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (출력만)
 * 입력 예시: (A에서) TOUCH / RELEASE
 * 예상 출력: [수신] TOUCH → 타이머 시작 → LED : RED → LED : GREEN → … → [수신] RELEASE → LED 꺼짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, TIMER_MS, TICKS_PER_STEP, colorOrder, REPORT, 메시지 문자열
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const int TIMER_MS = 200;
const int TICKS_PER_STEP = 5;
const boolean REPORT = false;   // true: 색 바뀔 때 A로 회신
const String MSG_TOUCH = "TOUCH";
const String MSG_RELEASE = "RELEASE";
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
String colorCode[] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};
volatile boolean running = false;
volatile boolean colorChanged = false;
volatile int intCount = 0;
volatile int stepIdx = 0;

// 타이머 ISR (0.2초)
void IRAM_ATTR timerISR() {
  if (!running) return;
  if (++intCount >= TICKS_PER_STEP) {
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

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  if (rx.equalsIgnoreCase(MSG_TOUCH)) {
    intCount = 0; stepIdx = 0; running = true; colorChanged = true; // 즉시 첫 색
    timer2.attach_ms(TIMER_MS, timerISR);
    Serial.println("타이머 시작");
  } else if (rx.equalsIgnoreCase(MSG_RELEASE)) {
    running = false;
    timer2.detach();
    RGBLED_Display(0);
    Serial.println("LED 꺼짐");
    if (REPORT) loraSend(PEER_ADDRESS, "@COLOR#OFF!");
  } else {
    Serial.println("알 수 없는 명령");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  loraSetup(); // 주소 115
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (colorChanged) {
    colorChanged = false;
    if (running) {
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("LED : " + color[c]);
      if (REPORT) loraSend(PEER_ADDRESS, "@COLOR#" + colorCode[c] + "!");
    }
  }
}
