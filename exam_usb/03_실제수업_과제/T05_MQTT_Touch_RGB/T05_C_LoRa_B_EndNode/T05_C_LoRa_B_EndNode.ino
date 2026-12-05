/*
 * ==================================================================
 * 코드명   : T05_C_LoRa_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 5주(2)를 MQTT 대신 LoRa로 (B 엔드노드 = 터치+RGB NodeMCU)
 * 구현 기능: 터치 상승 에지마다 색 한 칸 이동 (1 정방향: 끄기→빨강→초록→노랑→파랑→백색, 2 역방향),
 *            색을 시리얼에 출력하고 A(116)에 @TOUCH#<횟수>,<색코드>! 전송 (MQTT touchNum/ledColor 대체).
 *            방향 모드는 B 자신의 시리얼(원문 방식) 또는 A에서 온 LoRa "1"/"2" 로 변경, "reset" 으로 초기화.
 * 장/주차  : 14장 LoRa + 5장 디지털 입력 / 과제 5주(2)
 * 출처     : survey/TASKS.md 5.png, original_code/CH05/CH05-03_Touch_RGB_SerialEdge_book.txt, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치센서 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: T05_C_LoRa_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2) / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (B 시리얼) 1 / 2 / reset,  (A에서 LoRa) 1 / 2 / reset
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *                                         (터치) 터치 횟수: 3, 색: 노란색
 *   [수신] @TOUCH#3,YELLOW! (RSSI -40)    [송신] @TOUCH#3,YELLOW!
 *   [Progress] 3 / [Text Log] 노란색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, RISING_EDGE, 기본 모드
 * 원본 대비: 과제 원문의 MQTT 발행 → LoRa 전송으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : loraSend()는 300ms 대기 → 0.3초 안의 연속 터치는 놓칠 수 있음.
 *            터치=LOW 모듈이면 상승 에지 = 손 뗄 때 (터치 순간 원하면 RISING_EDGE=false)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = 2; // D4 터치센서
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean RISING_EDGE = true; // true: LOW→HIGH (원문), false: HIGH→LOW
char choice = '1';                // 기본 모드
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

boolean lastTouch = LOW;
boolean currentTouch = LOW;
int touchInputNum = 0;  // 터치 횟수 (누적)
int colorNum = 0;       // 색 번호 0~5
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"};
String colorCode[] = {"OFF", "RED", "GREEN", "YELLOW", "BLUE", "WHITE"}; // LoRa 전송용

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 4 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

// 현재 횟수·색을 A로 전송
void reportTouch() {
  loraSend(PEER_ADDRESS, "@TOUCH#" + String(touchInputNum) + "," + colorCode[colorNum] + "!");
}

// ===== [시험 수정 구간: 명령 처리] =====
// 시리얼 또는 LoRa로 들어온 명령 처리 (fromLoRa=true 면 결과를 A에 회신)
void processCmd(String in, boolean fromLoRa) {
  if (in == "1" || in == "2") {
    choice = in.charAt(0);
    Serial.println(choice == '1' ? "정방향 모드" : "역방향 모드");
    if (fromLoRa) loraSend(PEER_ADDRESS, "@MODE#" + in + "!");
  } else if (in.equalsIgnoreCase("reset")) {
    touchInputNum = 0; colorNum = 0; RGBLED_Display(0);
    Serial.println("초기화: 터치 횟수 0, 끄기");
    reportTouch();  // A 화면도 0 / 끄기로 갱신
  } else if (in.length() > 0) {
    Serial.println("1 / 2 / reset 만 가능");
    if (fromLoRa) loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  loraSetup(); // 주소 115
  lastTouch = digitalRead(touchSensorPin);
  Serial.println("1: 정방향(디폴트)  2: 역방향  reset: 초기화");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    processCmd(rx, true);
  }

  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    processCmd(in, false);
  }

  currentTouch = digitalRead(touchSensorPin);
  boolean edge = RISING_EDGE ? (lastTouch == LOW && currentTouch == HIGH)
                             : (lastTouch == HIGH && currentTouch == LOW);
  if (edge) {
    touchInputNum++;
    if (choice == '1') colorNum = (colorNum + 1) % 6;
    else               colorNum = (colorNum + 5) % 6;
    RGBLED_Display(colorNum);
    Serial.println("터치 횟수: " + String(touchInputNum) + ", 색: " + color[colorNum]);
    reportTouch();
  }
  lastTouch = currentTouch;
}
