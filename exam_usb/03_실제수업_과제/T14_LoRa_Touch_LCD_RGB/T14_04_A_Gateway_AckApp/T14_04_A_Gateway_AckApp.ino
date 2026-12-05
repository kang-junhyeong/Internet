/*
 * ==================================================================
 * 코드명   : T14_04_A_Gateway_AckApp
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) 응용 게이트웨이 (ACK 확인·재전송·게이트웨이 reset)
 * 구현 기능: 터치(HIGH→LOW, 인터럽트)마다 카운트 증가 → 엔드노드로 숫자 전송 (기본판과 같은 "3" 형식)
 *            엔드노드가 "ACK=3,RED" 로 회신 → 게이트웨이 모니터에 "엔드노드 표시 확인" 출력
 *            ACK_TIMEOUT(3초) 안에 ACK 가 없으면 1회 재전송, 그래도 없으면 "[타임아웃]" 출력
 *            게이트웨이 시리얼 명령: reset (양쪽 초기화: 카운트 0 + 엔드노드에 reset 전송) / status (현재 카운트 출력)
 *            엔드노드가 보낸 "reset" 수신 → 카운트 0 (기본 과제 동작)
 * 장/주차  : 14장 LoRa + 8장 인터럽트 / 과제 14주(1) 응용 (예상 변형: "게이트웨이에도 표시", "수신 확인")
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3·§4(ACK 방식: 3초 타임아웃 후 1회 재전송)·§5,
 *            original_code/CH08-06 (attachInterrupt FALLING), original_code/CH14 sendData()
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치 1   (상대 보드: T14_04_B_EndNode_AckApp)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / 터치 S-D4(GPIO2), V-3V3, R-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1184 / 상대 1183 / NETWORKID 6
 * 메시지   : A→B "3"(숫자), "reset"   /   B→A "ACK=3,RED"(색: OFF/RED/GREEN/BLUE), "reset"
 * 입력 예시/예상 출력:
 *   [게이트웨이 1184 모니터]                         [엔드노드 1183 모니터]
 *   (터치) [터치] 카운트 1 / [송신] 1                  [수신] 1 (from 1184) → LCD 1, RGB RED / [송신] ACK=1,RED
 *   [수신] ACK=1,RED (from 1183, RSSI -40)
 *   [확인] 엔드노드 표시 = 1 (RED)
 *   (엔드노드 전원 꺼짐) [송신] 2 ... [재전송] 2 ... [타임아웃] 2 에 대한 ACK 없음
 *   > status → 현재 카운트 2
 *   > reset  → 카운트 0 / [송신] reset                [수신] reset (from 1184) → LCD 0, RGB OFF / [송신] ACK=0,OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, ACK_TIMEOUT, 터치 핀
 * 원본 대비: 해당 없음(자체 작성). 기본 엔드노드(T14_01_B)와도 통신은 됨(ACK 가 없어 타임아웃만 출력).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소
#define PEER_ADDRESS 1183    // 엔드노드 주소
#define NETWORK_ID   6       // 두 보드 동일
const int touchSensorPin = D4;            // 터치스위치 S (GPIO2)
const unsigned long DEBOUNCE_MS = 200;    // 중복 인터럽트 무시 시간
const unsigned long ACK_TIMEOUT = 3000;   // ACK 기다리는 시간(ms). SF10 왕복 ≈ 1초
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

volatile int touchInputNum = 0;           // 터치 횟수
volatile boolean touchFlag = false;       // 터치 발생 표시
volatile unsigned long lastTouchTime = 0;
int pendingCount = -1;                    // ACK 기다리는 숫자 (-1 = 없음)
unsigned long sendTime = 0;               // 마지막 송신 시각
boolean retried = false;                  // 재전송 했는지

// 터치 ISR: 카운트와 플래그만
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;
  lastTouchTime = now;
  touchInputNum++;
  touchFlag = true;
}

// 숫자 송신 + ACK 대기 시작
void sendCount(int count) {
  loraSend(PEER_ADDRESS, String(count));
  pendingCount = count;
  sendTime = millis();
  retried = false;
}

// 카운트 0 으로 (ISR 공유 변수 보호)
void clearCount() {
  noInterrupts();
  touchInputNum = 0;
  touchFlag = false;
  interrupts();
  pendingCount = -1;
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  loraSetup();
  pinMode(touchSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
  Serial.println("게이트웨이(" + String(MY_ADDRESS) + ") 준비 [ACK 응용]. 명령: reset / status");
}

void loop() {
  // 1) 터치 → 숫자 송신
  if (touchFlag) {
    noInterrupts();
    touchFlag = false;
    int count = touchInputNum;
    interrupts();
    Serial.println("[터치] 카운트 " + String(count));
    sendCount(count);
  }

  // 2) LoRa 수신: ACK 또는 reset
  String rx = loraReceive();
  if (rx.length() > 0 && rxAddress == PEER_ADDRESS) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.equalsIgnoreCase("reset")) {                 // 엔드노드 시리얼에서 reset
      clearCount();
      Serial.println("터치 입력 초기화 → 카운트 0");
    } else if (rx.startsWith("ACK=")) {                 // "ACK=3,RED"
      String body = rx.substring(4);
      int comma = body.indexOf(',');
      int n = (comma < 0 ? body : body.substring(0, comma)).toInt();
      String color = (comma < 0) ? "" : body.substring(comma + 1);
      Serial.println("[확인] 엔드노드 표시 = " + String(n) + " (" + color + ")");
      if (n == pendingCount) pendingCount = -1;         // 기다리던 ACK 도착
    }
  }

  // 3) ACK 타임아웃 → 1회 재전송
  if (pendingCount >= 0 && millis() - sendTime > ACK_TIMEOUT) {
    if (!retried) {
      Serial.print("[재전송] ");
      int n = pendingCount;
      sendCount(n);
      retried = true;
    } else {
      Serial.println("[타임아웃] " + String(pendingCount) + " 에 대한 ACK 없음 (엔드노드 전원/주소/NETWORKID 확인)");
      pendingCount = -1;
    }
  }

  // 4) 게이트웨이 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset")) {
      clearCount();
      Serial.println("> reset → 카운트 0");
      loraSend(PEER_ADDRESS, "reset");                  // 엔드노드도 0 / 꺼짐
    } else if (cmd.equalsIgnoreCase("status")) {
      Serial.println("> status → 현재 카운트 " + String(touchInputNum));
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (reset / status)");
    }
  }
}
