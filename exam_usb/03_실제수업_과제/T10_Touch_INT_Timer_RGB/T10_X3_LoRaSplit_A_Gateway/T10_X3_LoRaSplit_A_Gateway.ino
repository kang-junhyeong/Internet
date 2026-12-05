/*
 * ==================================================================
 * 코드명   : T10_X3_LoRaSplit_A_Gateway
 * 분류     : [자체] 과제 10주 응용 — 터치는 A 보드, RGB LED·타이머는 B 보드 (과제 14주식 역할 분리)
 * 구현 기능: A(116)의 터치스위치 CHANGE 인터럽트 → 터치(하강 에지)면 "TOUCH", 뗌(상승 에지)이면 "RELEASE" 를
 *            B(115)로 LoRa 전송. B가 REPORT=true 일 때 보내는 @COLOR#..! 를 "[Text Log]" 로 출력.
 *            시리얼에서 TOUCH / RELEASE 를 직접 입력해도 전송(터치 센서 없이 시험용).
 * 장/주차  : 14장 LoRa + 8장 인터럽트 / 과제 10주·14주 응용
 * 출처     : survey/TASKS.md 10.png·14.png, LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 1   (짝: T10_X3_LoRaSplit_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 터치 S-D4(GPIO2), V-3V3, G-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (터치) / TOUCH / RELEASE
 * 예상 출력:
 *   [A 모니터]                      [B 모니터]
 *   터치 → [송신] TOUCH             [수신] TOUCH → 타이머 시작 → LED : RED → (1초) GREEN …
 *   뗌   → [송신] RELEASE           [수신] RELEASE → LED 꺼짐 (LoRa 지연 약 0.3~0.5초)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 터치 핀, TOUCH_ACTIVE_LOW, 메시지 문자열
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : 원 과제의 "떼면 바로 꺼짐"은 LoRa 전송 시간만큼 늦어짐(SF10 기준 수백 ms) — 답안에 명시할 것
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = 2; // D4
const boolean TOUCH_ACTIVE_LOW = true;
const String MSG_TOUCH = "TOUCH";
const String MSG_RELEASE = "RELEASE";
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

volatile boolean touchActive = false;
volatile boolean touchStart = false;
volatile boolean touchEnd = false;

// 터치 CHANGE ISR — 플래그만
void IRAM_ATTR touchChange() {
  boolean level = digitalRead(touchSensorPin);
  boolean touched = TOUCH_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
  if (touched && !touchActive)      { touchActive = true;  touchStart = true; }
  else if (!touched && touchActive) { touchActive = false; touchEnd = true; }
}

// B 메시지 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  int sep = rx.indexOf('#');
  if (rx.startsWith("@COLOR#") && rx.endsWith("!")) {
    String v = rx.substring(sep + 1, rx.length() - 1);
    Serial.println("[Text Log] " + String(v == "OFF" ? "꺼짐" : v));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  loraSetup(); // 주소 116
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchChange, CHANGE);
  Serial.println("=== A: 터치하면 TOUCH, 떼면 RELEASE 를 B로 전송 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (touchStart) { touchStart = false; Serial.println("터치"); loraSend(PEER_ADDRESS, MSG_TOUCH); }
  if (touchEnd)   { touchEnd = false;   Serial.println("뗌");   loraSend(PEER_ADDRESS, MSG_RELEASE); }

  if (Serial.available()) {               // 센서 없이 시험용
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) { Serial.println("> " + cmd); loraSend(PEER_ADDRESS, cmd); }
  }
}
