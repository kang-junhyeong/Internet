/*
 * ==================================================================
 * 코드명   : T14_03_A_Gateway_Frame
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) 게이트웨이 (프레임 형식판)
 * 구현 기능: 터치(HIGH→LOW, 인터럽트)마다 카운트 증가 → 엔드노드로 프레임 "@CNT#3!" 전송.
 *            엔드노드가 프레임 "@RESET#0!" 을 보내면 카운트 0. 형식이 틀린 메시지는 "[무효]" 출력 후 무시.
 *            (시험에서 "시작문자/구분자/종료문자 프레임으로 보내라"는 조건이 붙을 때 사용)
 * 장/주차  : 14장 LoRa + 8장 인터럽트 + 12장 프레임 / 과제 14주(1) 응용
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3·§4(프레임 "@CMD#VAL!")·§5, original_code/CH12-05 프레임 방식,
 *            original_code/CH08-06 (attachInterrupt FALLING), original_code/CH14 sendData()
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 1   (상대 보드: T14_03_B_EndNode_Frame)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 터치 S-D4(GPIO2), V-3V3, R-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1184 / 상대 1183 / NETWORKID 6
 * 메시지   : A→B "@CNT#<숫자>!"   /   B→A "@RESET#0!"
 * 입력 예시/예상 출력:
 *   [게이트웨이 1184 모니터]                    [엔드노드 1183 모니터]
 *   (터치) [터치] 카운트 1 / [송신] @CNT#1!      [수신] @CNT#1! (from 1184) → LCD 1, RGB 빨강(R)
 *   [수신] @RESET#0! (from 1183)                > reset → LCD 0, RGB 꺼짐 / [송신] @RESET#0!
 *   터치 입력 초기화 → 카운트 0
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, FRAME_START/SEP/END(예: '!','@','#' 로 바꾸면 과제 13주 형식)
 *            ※ 프레임 문자를 바꾸면 엔드노드도 똑같이 바꿀 것
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소
#define PEER_ADDRESS 1183    // 엔드노드 주소
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = D4;           // 터치스위치 S (GPIO2)
const unsigned long DEBOUNCE_MS = 200;   // 중복 인터럽트 무시 시간
const char FRAME_START = '@';            // 시작문자
const char FRAME_SEP   = '#';            // 구분자
const char FRAME_END   = '!';            // 종료문자
String CMD_COUNT = "CNT";                // 카운트 명령 이름
String CMD_RESET = "RESET";              // 리셋 명령 이름
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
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
// ===== LoRa 공통 코드 블록 끝 =====

volatile int touchInputNum = 0;          // 터치 횟수
volatile boolean touchFlag = false;      // 터치 발생 표시
volatile unsigned long lastTouchTime = 0;
String frameCmd = "";                    // 분석한 프레임의 명령 이름
String frameVal = "";                    // 분석한 프레임의 값

// 터치 ISR: 카운트와 플래그만 (Serial/delay/LoRa 금지)
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;
  lastTouchTime = now;
  touchInputNum++;
  touchFlag = true;
}

// 프레임 만들기: makeFrame("CNT", "3") → "@CNT#3!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// 프레임 분석: "@CMD#VAL!" → frameCmd, frameVal. 형식이 맞으면 true
bool parseFrame(String s) {
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.indexOf(FRAME_END, sp + 1);
  if (st < 0 || sp < 0 || en < 0) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return frameCmd.length() > 0;
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  pinMode(touchSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);   // 터치 순간
  Serial.println("게이트웨이(" + String(MY_ADDRESS) + ") 준비 [프레임]: 터치마다 " + makeFrame(CMD_COUNT, "n") + " 전송");
}

void loop() {
  // 1) 터치 → "@CNT#n!" 송신
  if (touchFlag) {
    noInterrupts();
    touchFlag = false;
    int count = touchInputNum;
    interrupts();
    Serial.println("[터치] 카운트 " + String(count));
    loraSend(PEER_ADDRESS, makeFrame(CMD_COUNT, String(count)));
  }

  // 2) "@RESET#0!" 수신 → 카운트 0
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (!parseFrame(rx)) {
      Serial.println("[무효] 프레임 형식 아님 → 무시");
    } else if (frameCmd == CMD_RESET) {
      noInterrupts();
      touchInputNum = 0;
      touchFlag = false;
      interrupts();
      Serial.println("터치 입력 초기화 → 카운트 0");
    } else {
      Serial.println("[무효] 알 수 없는 명령 " + frameCmd);
    }
  }
}
