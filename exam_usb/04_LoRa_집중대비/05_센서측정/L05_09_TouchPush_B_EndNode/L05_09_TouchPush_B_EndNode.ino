/*
 * ==================================================================
 * 코드명   : L05_09_TouchPush_B_EndNode
 * 분류     : [자체] LoRa 터치스위치(버튼) 상태+횟수 푸시 (교재 실험 5-3 에지 선택 구조 응용)
 * 구현 기능: 엔드노드(115). D4 터치/버튼 상태가 바뀔 때마다 "@TOUCH#상태,횟수!" 를 A(116)로 푸시
 *            횟수는 EDGE_MODE 에 맞는 에지에서만 1 증가 ('1'=하강 HIGH→LOW(기본, 과제 14주), '2'=상승, '3'=둘 다)
 *            A 요청: "TOUCH" → 현재 "@TOUCH#상태,횟수!", "RESET" → 횟수 0 후 "@TOUCH#상태,0!"
 * 장/주차  : 14장 LoRa + 5장 디지털 입력 / 5·14주 (과제 14주 터치 카운트 전송과 같은 구조)
 * 출처     : 자체 제작 (근거: original_code/CH05/CH05-03_Touch_RGB_SerialEdge_book.txt, survey/TASKS.md 14.png)
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치센서(또는 푸시버튼) 1 (짝: L05_09_TouchPush_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치센서 VCC-3V3, GND-GND, SIG-D4(GPIO2) / 푸시버튼이면 D4-버튼-GND + INPUT_PULLUP(USE_PULLUP true)
 *            ※ D4=온보드 LED 핀 → 입력 상태에 따라 B 온보드 LED가 같이 변함(정상). 리셋 순간 터치 금지
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (터치)  /  [A 모니터] TOUCH  /  RESET
 * 예상 출력: [B 모니터] 터치 입력 상태 0, 횟수 1      [A 모니터] [수신] @TOUCH#0,1! (RSSI -40)
 *                       [송신] @TOUCH#0,1!                         => 상태: 0(LOW)  횟수: 1  (A LED ON)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 입력 핀, 에지 모드, 풀업, 디바운스, 이름
 * 원본 대비: 자체 제작 (교재 lastTouch/currentTouch/touchInputNum/choice 구조 유지, 디바운스 추가)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const int touchSensorPin = D4;   // 터치/버튼 입력 (교재 GPIO2 = D4)
const bool USE_PULLUP = false;   // 푸시버튼(GND로 연결)이면 true
char choice = '1';               // 카운트 에지: '1' 하강(HIGH→LOW), '2' 상승, '3' 둘 다 (교재 메뉴와 같음)
const bool PUSH_EVERY_CHANGE = true;  // true=상태 바뀔 때마다 푸시, false=카운트될 때만 푸시
const unsigned long DEBOUNCE_MS = 50; // 채터링 무시 시간(ms)
String CMD_TOUCH = "TOUCH";
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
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
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}

boolean lastTouch = LOW;         // 이전 상태 (교재 변수명)
boolean currentTouch = LOW;      // 현재 상태
int touchInputNum = 0;           // 터치 횟수
unsigned long lastChangeTime = 0;

// 현재 상태,횟수 프레임
String touchFrame() {
  return makeFrame(CMD_TOUCH, String(currentTouch ? 1 : 0) + "," + String(touchInputNum));
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, USE_PULLUP ? INPUT_PULLUP : INPUT);
  loraSetup();
  lastTouch = digitalRead(touchSensorPin);
  currentTouch = lastTouch;
  Serial.println("L05_09 B: 터치 상태 변화 시 A로 푸시 (에지 모드 " + String(choice) + ")");
}

void loop() {
  boolean reading = digitalRead(touchSensorPin);
  if (reading != lastTouch && millis() - lastChangeTime > DEBOUNCE_MS) {   // 상태 변화 (디바운스)
    lastChangeTime = millis();
    currentTouch = reading;
    bool counted = false;
    switch (choice) {
      case '1': if (!currentTouch) counted = true; break;   // 하강 에지
      case '2': if (currentTouch) counted = true; break;    // 상승 에지
      case '3': counted = true; break;                      // 둘 다
    }
    if (counted) touchInputNum++;
    Serial.println("터치 입력 상태 " + String(currentTouch ? 1 : 0) + ", 횟수 " + String(touchInputNum));
    if (PUSH_EVERY_CHANGE || counted) loraSend(PEER_ADDRESS, touchFrame());
    lastTouch = currentTouch;
  }

  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    String item = requestItem(rx);
    if (item == "RESET") {
      touchInputNum = 0;
      Serial.println("횟수 초기화");
      loraSend(PEER_ADDRESS, touchFrame());
    } else if (item == CMD_TOUCH) {
      loraSend(PEER_ADDRESS, touchFrame());
    } else {
      loraSend(PEER_ADDRESS, makeFrame("ERR", "UNKNOWN"));
    }
  }

  if (Serial.available()) {      // B 모니터에서 reset 입력해도 초기화 (과제 14주 방식)
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      touchInputNum = 0;
      Serial.println("횟수 초기화 (로컬)");
      loraSend(PEER_ADDRESS, touchFrame());
    }
  }
}
