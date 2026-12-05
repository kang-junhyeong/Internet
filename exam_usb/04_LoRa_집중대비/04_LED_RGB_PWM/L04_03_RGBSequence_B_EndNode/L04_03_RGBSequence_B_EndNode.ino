/*
 * ==================================================================
 * 코드명   : L04_03_RGBSequence_B_EndNode
 * 분류     : [자체] 과제 4주(2) "Up/Down RGB 순차 제어"를 MQTT 대신 LoRa로 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). 색 상태 0~4 (0 끄기,1 빨강,2 초록,3 파랑,4 백색)를 보관하고
 *            UP → (상태+1)%5, DOWN → (상태+4)%5 (= 한 칸 뒤로, 0에서 DOWN 하면 4 백색)
 *            AUTO → millis()로 AUTO_INTERVAL마다 자동 UP, AUTO DOWN → 자동 DOWN, STOP → 정지
 *            STATUS → 현재 색 회신. UP/DOWN을 받으면 자동 순환은 멈추고 한 칸 이동.
 *            회신: @COLOR#<색>! (UP/DOWN/STOP/STATUS), @ACK#AUTO!, 모르는 명령 @ERR#UNKNOWN!
 *            대소문자 무시 ("Up", "up" 모두 가능 — 과제 원문은 "Up"/"Down")
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 과제 4주·14주
 * 출처     : survey/TASKS.md 4.png, original_code/CH04/CH04-04_RGBSequence_lec.txt(RGBLED_Display),
 *            CH04/CH04-02 millis 블링크 구조, LORA_PROTOCOL.md §3
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: L04_03_RGBSequence_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치         | NodeMCU 핀          |
 *            | LoRa TXD     | D6 (GPIO12)         |
 *            | LoRa RXD     | D5 (GPIO14)         |
 *            | LoRa VDD     | 3V3                 |
 *            | RGB R / G / B| D1(GPIO5) / D2(GPIO4) / D3(GPIO0) 각 220Ω |
 *            | RGB 공통(−)  | GND                 |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) UP / DOWN / AUTO / AUTO DOWN / STOP / STATUS
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > UP                                    [수신] UP (보낸 주소 116, RSSI -41)
 *   [송신] UP                               빨간색 LED ON
 *   [수신] @COLOR#RED! (RSSI -40)           [송신] @COLOR#RED!
 *   현재 색: RED
 *   > AUTO                                  [수신] AUTO (보낸 주소 116, RSSI -41)
 *   [송신] AUTO                             자동 순환 시작 (UP)
 *   [수신] @ACK#AUTO! (RSSI -40)            [송신] @ACK#AUTO!
 *   결과: 성공 → AUTO                       초록색 LED ON → (1초) 파란색 LED ON → (1초) 백색 LED ON …
 *   > STOP                                  [수신] STOP …  자동 순환 정지
 *   [송신] STOP                             [송신] @COLOR#BLUE!
 *   [수신] @COLOR#BLUE! (RSSI -40)
 *   현재 색: BLUE
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, RGB 핀, AUTO_INTERVAL, AUTO_REPORT, 명령 문자열
 * 원본 대비: 강의 4주 [실습1] for+delay 순환 → 명령/millis 기반으로 변경 (delay 없이 LoRa 수신 계속)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D3(GPIO0) 부팅 시 HIGH 필요 (교재 회로와 동일). AUTO_REPORT=true 면 매 단계 송신 →
 *            A가 명령을 보내는 순간과 겹치면 충돌 가능 (기본 false)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5;  // D1 빨간색
const int gLedPin = 4;  // D2 초록색
const int bLedPin = 0;  // D3 파란색
const unsigned long AUTO_INTERVAL = 1000;  // 자동 순환 간격(ms)
const boolean AUTO_REPORT = false;         // true: 자동 순환 때마다 A로 색 회신 (충돌 주의)
const String CMD_UP   = "UP";
const String CMD_DOWN = "DOWN";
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

String colorName[5] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};  // 회신용 색 이름
int colorIndex = 0;            // 현재 색 상태 0~4
boolean autoMode = false;      // 자동 순환 중인지
int autoDir = 1;               // 자동 방향 (+1 UP, -1 DOWN)
unsigned long lastTime = 0;    // 마지막 자동 변경 시각

// 교수님 RGBLED_Display() (0: 꺼짐, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("LED 끄기");
    break;
    case 1 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("빨간색 LED ON");
    break;
    case 2 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("초록색 LED ON");
    break;
    case 3 :
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("파란색 LED ON");
    break;
    case 4 :
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("백색 LED ON");
    break;
  }
}

// 색 상태를 dir(+1/-1)만큼 이동하고 표시 (0~4를 돌아가며)
void stepColor(int dir) {
  colorIndex = (colorIndex + dir + 5) % 5;   // -1이면 +4와 같음 → 0에서 DOWN 하면 4
  RGBLED_Display(colorIndex);
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  String cmd = rx;
  cmd.toUpperCase();                       // 대소문자 무시
  if (cmd == CMD_UP) {
    autoMode = false;
    stepColor(1);
    loraSend(PEER_ADDRESS, "@COLOR#" + colorName[colorIndex] + "!");
  }
  else if (cmd == CMD_DOWN) {
    autoMode = false;
    stepColor(-1);
    loraSend(PEER_ADDRESS, "@COLOR#" + colorName[colorIndex] + "!");
  }
  else if (cmd == "AUTO" || cmd == "AUTO UP") {
    autoMode = true;  autoDir = 1;  lastTime = millis();
    Serial.println("자동 순환 시작 (UP)");
    loraSend(PEER_ADDRESS, "@ACK#AUTO!");
  }
  else if (cmd == "AUTO DOWN") {
    autoMode = true;  autoDir = -1; lastTime = millis();
    Serial.println("자동 순환 시작 (DOWN)");
    loraSend(PEER_ADDRESS, "@ACK#AUTO DOWN!");
  }
  else if (cmd == "STOP") {
    autoMode = false;
    Serial.println("자동 순환 정지");
    loraSend(PEER_ADDRESS, "@COLOR#" + colorName[colorIndex] + "!");
  }
  else if (cmd == "STATUS") {
    loraSend(PEER_ADDRESS, "@COLOR#" + colorName[colorIndex] + "!");
  }
  else {
    Serial.println("알 수 없는 명령");
    loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);         // 시작은 꺼짐
  loraSetup();               // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 자동 순환: delay 없이 millis로 시간 검사 → 순환 중에도 STOP 수신 가능
  if (autoMode && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    stepColor(autoDir);
    if (AUTO_REPORT) loraSend(PEER_ADDRESS, "@COLOR#" + colorName[colorIndex] + "!");
  }
}
