/*
 * ==================================================================
 * 코드명   : L06_05_Touch14Frame_A_Gateway
 * 분류     : [자체] 과제 14주(1) 재현 — 프레임 형식판 게이트웨이 (@이름#값!)
 * 구현 기능: 게이트웨이(A, 주소 1184). 과제 14 동작을 교재 12·13장 프레임 형식으로 주고받음.
 *              터치(HIGH→LOW)마다 카운트+1 → "@TOUCH#3!" 전송 → 엔드노드 "@ACK#TOUCH=3!" 확인
 *              엔드노드 "@RESET#0!" 수신 → 카운트 0 → "@ACK#RESET!" 회신
 *              시리얼: reset (여기서 초기화 → "@TOUCH#0!") / status (현재 카운트)
 *              확인 응답이 3초 안에 없으면 1회 재전송.
 *            프레임 문자(FRAME_START/SEP/END)를 바꾸면 과제 13 스타일 "!TOUCH@3#" 로도 사용 가능
 *            (엔드노드도 똑같이 바꿀 것).
 * 장/주차  : 14장 LoRa + 5장 터치 + 8장 인터럽트 + 12·13장 프레임 / 과제 14주
 * 출처     : survey/TASKS.md 13.png·14.png, original_code/CH05/CH05-02_Touch_RGB_book.txt,
 *            CH08/CH08-04_PIRExtINT_book.txt, LORA_PROTOCOL.md §2·§3·§4
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 모듈 1   (짝: L06_05_Touch14Frame_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치                 | NodeMCU 핀                  |
 *            | LoRa TXD / RXD       | D6 (GPIO12) / D5 (GPIO14)   |
 *            | LoRa VDD / GND       | 3V3 / GND                   |
 *            | 터치 SIG(OUT)        | D4 (GPIO2)                  |
 *            | 터치 VCC / GND       | 3V3 / GND                   |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL)
 * 입력 예시: (터치) / status / reset
 * 예상 출력:
 *   [A 게이트웨이 모니터]                    [B 엔드노드 모니터]                         [B LCD]
 *   터치 횟수: 3                             [수신] @TOUCH#3! (보낸 주소 1184, RSSI -42) |COUNT : 3       |
 *   [송신] @TOUCH#3!                         카운트 3 → BLUE                             |COLOR : BLUE    |
 *   [수신] @ACK#TOUCH=3! (RSSI -41)          [송신] @ACK#TOUCH=3!
 *   엔드노드 표시 확인: 3
 *                                            > reset
 *                                            LCD 0, LED 꺼짐 → @RESET#0! 전송
 *   [수신] @RESET#0! (RSSI -41)              [송신] @RESET#0!
 *   엔드노드 요청으로 터치 횟수 0 초기화
 *   [송신] @ACK#RESET!                       [수신] @ACK#RESET! … 게이트웨이 초기화 확인
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(1184/1183), NETWORK_ID, 터치 핀/에지, 프레임 문자, 이름
 * 원본 대비: 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D4 부팅 시 HIGH 필요 → 리셋 순간 터치 금지. 터치=HIGH 모듈이면 TOUCH_EDGE=RISING.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 내 LoRa 주소 (게이트웨이)
#define PEER_ADDRESS 1183    // 상대 LoRa 주소 (엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = 2;                  // D4 터치센서
#define TOUCH_EDGE FALLING                     // HIGH→LOW(터치할 때). 터치=HIGH 모듈이면 RISING
const unsigned long DEBOUNCE_MS = 200;         // 떨림 방지 시간
const unsigned long ACK_TIMEOUT = 3000;        // 확인 대기 시간
const String FRAME_START = "@";   // 프레임 시작 (과제 13 스타일: "!")
const String FRAME_SEP   = "#";   // 구분       (과제 13 스타일: "@")
const String FRAME_END   = "!";   // 끝         (과제 13 스타일: "#")
const String NAME_TOUCH  = "TOUCH";   // 카운트 프레임 이름
const String NAME_RESET  = "RESET";   // 초기화 프레임 이름
const String NAME_ACK    = "ACK";     // 확인 프레임 이름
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

volatile int touchInputNum = 0;            // 터치 입력 횟수
volatile boolean touchFlag = false;        // 새 터치 플래그
volatile unsigned long lastTouchTime = 0;  // 디바운스용

String frameName = "";          // 받은 프레임 이름
String frameValue = "";         // 받은 프레임 값
int lastSentCount = 0;          // 마지막으로 보낸 카운트
int lastAckCount = -1;          // 엔드노드가 확인한 카운트
boolean waitingAck = false;
unsigned long sendTime = 0;
int retryCount = 0;

// 터치 ISR: 카운트 증가 + 플래그 (ISR 안 Serial 금지)
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastTouchTime > DEBOUNCE_MS) {
    touchInputNum++;
    touchFlag = true;
    lastTouchTime = now;
  }
}

// 프레임 만들기: makeFrame("TOUCH","3") → "@TOUCH#3!"
String makeFrame(String name, String value) {
  return FRAME_START + name + FRAME_SEP + value + FRAME_END;
}

// 프레임 분석: 맞으면 true, frameName/frameValue 저장
boolean parseFrame(String s) {
  if (!s.startsWith(FRAME_START) || !s.endsWith(FRAME_END)) return false;
  int sep = s.indexOf(FRAME_SEP, FRAME_START.length());
  if (sep < 0) return false;
  frameName  = s.substring(FRAME_START.length(), sep);
  frameValue = s.substring(sep + FRAME_SEP.length(), s.length() - FRAME_END.length());
  frameName.trim();  frameName.toUpperCase();
  frameValue.trim();
  return true;
}

// 카운트 0 (ISR과 충돌 방지)
void resetCount() {
  noInterrupts();
  touchInputNum = 0;
  touchFlag = false;
  interrupts();
}

// 카운트 프레임 전송 + 확인 대기
void sendCount(int count) {
  lastSentCount = count;
  retryCount = 0;
  loraSend(PEER_ADDRESS, makeFrame(NAME_TOUCH, String(count)));
  waitingAck = true;
  sendTime = millis();
}

// 확인 타임아웃 → 1회 재전송
void checkTimeout() {
  if (waitingAck && millis() - sendTime > ACK_TIMEOUT) {
    if (retryCount < 1) {
      retryCount++;
      Serial.println("[타임아웃] 엔드노드 확인 없음 → 재전송");
      loraSend(PEER_ADDRESS, makeFrame(NAME_TOUCH, String(lastSentCount)));
      sendTime = millis();
    } else {
      Serial.println("[실패] 엔드노드 응답 없음 — 주소/NETWORKID/전원 확인");
      waitingAck = false;
    }
  }
}

// 엔드노드 프레임 처리
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    Serial.println("프레임 아님 → 무시");
    return;
  }
  if (frameName == NAME_ACK && frameValue.startsWith(NAME_TOUCH + "=")) {   // @ACK#TOUCH=3!
    lastAckCount = frameValue.substring(NAME_TOUCH.length() + 1).toInt();
    if (lastAckCount == lastSentCount) waitingAck = false;
    Serial.println("엔드노드 표시 확인: " + String(lastAckCount));
  }
  else if (frameName == NAME_RESET) {                                      // @RESET#0!
    resetCount();
    lastSentCount = 0;
    lastAckCount = 0;
    waitingAck = false;
    Serial.println("엔드노드 요청으로 터치 횟수 0 초기화");
    loraSend(PEER_ADDRESS, makeFrame(NAME_ACK, NAME_RESET));                // @ACK#RESET!
  }
  else {
    Serial.println("모르는 프레임: " + frameName);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  loraSetup();                      // LoRa 설정 (주소 1184)
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchISR, TOUCH_EDGE);
  Serial.println("게이트웨이(프레임판) 준비 — 터치 / status / reset");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (touchFlag) {
    noInterrupts();
    int count = touchInputNum;
    touchFlag = false;
    interrupts();
    Serial.println("터치 횟수: " + String(count));
    sendCount(count);
  }

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("> " + cmd);
    if (cmd.equalsIgnoreCase("status")) {
      Serial.println("현재 터치 횟수: " + String(touchInputNum) + " (엔드노드 확인: " + String(lastAckCount) + ")");
    } else if (cmd.equalsIgnoreCase("reset")) {
      resetCount();
      Serial.println("게이트웨이에서 초기화 → 엔드노드에 0 전송");
      sendCount(0);
    } else if (cmd.length() > 0) {
      Serial.println("명령: status / reset");
    }
  }

  checkTimeout();
}
