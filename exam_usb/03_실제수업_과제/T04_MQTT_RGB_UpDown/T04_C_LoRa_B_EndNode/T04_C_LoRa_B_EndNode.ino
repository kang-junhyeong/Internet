/*
 * ==================================================================
 * 코드명   : T04_C_LoRa_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 4주(2)를 MQTT 대신 LoRa로 (B 엔드노드 = NodeMCU+RGB LED 역할)
 * 구현 기능: B(주소 115)가 A(116)에서 온 Up/Down(대소문자 무시)에 따라 RGB 색 상태 0~4를 한 칸씩 이동
 *            (끄기→빨간색→초록색→파란색→백색→끄기, Down은 역순). 매번 @COLOR#<색>! 회신.
 *            Status → 현재 색 회신, 모르는 명령 → @ERR#UNKNOWN!
 *            AUTO_MODE=true 면 Up/Down 이 방향 선택, AUTO_INTERVAL마다 자동 이동(회신은 AUTO_REPORT로 선택).
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 과제 4주(2)
 * 출처     : survey/TASKS.md 4.png, LORA_PROTOCOL.md §3·§5, original_code/CH05/CH05-07(RGBLED_Display 구조)
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: T04_C_LoRa_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND  (LORA_PROTOCOL §5 LCD 없을 때)
 * 시리얼   : 115200 bps (출력만)
 * 입력 예시: (A에서) Up / Down / Status
 * 예상 출력:
 *   [A 모니터]                         [B 모니터]
 *   > Down                             [수신] Down (보낸 주소 116, RSSI -40)
 *   [송신] Down                        RGB LED : 백색
 *   [수신] @COLOR#WHITE! (RSSI -41)    [송신] @COLOR#WHITE!
 *   [Text Log] 백색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, RGB 핀, AUTO_MODE, 명령 문자열
 * 원본 대비: 과제 원문의 MQTT 수신·발행 → LoRa 수신·회신으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5; // D1 빨간색
const int gLedPin = 4; // D2 초록색
const int bLedPin = 0; // D3 파란색
const String CMD_UP = "Up";
const String CMD_DOWN = "Down";
const boolean AUTO_MODE = false;          // true: 방향 선택 후 자동 순환
const unsigned long AUTO_INTERVAL = 1000; // 자동 순환 간격(ms)
const boolean AUTO_REPORT = false;        // 자동 순환 때마다 회신할지 (true면 A 송신과 충돌 가능)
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

String color[] = {"끄기", "빨간색", "초록색", "파란색", "백색"}; // 표시용 한글
String colorCode[] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};  // LoRa 회신용 영문
int colorIndex = 0;          // 현재 색 상태 0~4
int autoDir = 0;             // 자동 순환 방향
unsigned long lastTime = 0;  // 자동 순환 마지막 변경 시각

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
  Serial.println("RGB LED : " + color[Num]);
}

// 색 상태를 dir만큼 이동하고 표시
void stepColor(int dir) {
  colorIndex = (colorIndex + dir + 5) % 5;
  RGBLED_Display(colorIndex);
}

// 현재 색 회신
void replyColor() {
  loraSend(PEER_ADDRESS, "@COLOR#" + colorCode[colorIndex] + "!");
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  int dir = 0;
  if (rx.equalsIgnoreCase(CMD_UP)) dir = 1;
  else if (rx.equalsIgnoreCase(CMD_DOWN)) dir = -1;
  else if (rx.equalsIgnoreCase("Status")) { replyColor(); return; }
  else { Serial.println("알 수 없는 명령"); loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!"); return; }

  if (AUTO_MODE) { autoDir = dir; lastTime = millis(); }
  stepColor(dir);
  replyColor();
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);   // 시작은 끄기
  loraSetup();         // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (AUTO_MODE && autoDir != 0 && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    stepColor(autoDir);
    if (AUTO_REPORT) replyColor();
  }
}
