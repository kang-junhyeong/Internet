/*
 * ==================================================================
 * 코드명   : L07_05_IntTimerRGB_A_Gateway
 * 분류     : [자체] 보충/응용 (과제 10주 로직을 LoRa로 분리 — 교재 실험 8-4 + 9-5 + 14-3)
 * 구현 기능: 게이트웨이 터치스위치 CHANGE 인터럽트 → 터치(하강에지, LOW) 시 "@RGB#START!",
 *            뗄 때(상승에지, HIGH) "@RGB#STOP!" 를 엔드노드(115)로 송신.
 *            엔드노드가 0.2초 Ticker로 1초마다 RGB 색을 바꾸고 "@COLOR#색!" 으로 보고 → 출력
 *            (과제 10주의 "MQTT Text Log 색 모니터링"을 LoRa 보고로 대체)
 *            START/STOP은 "@ACK#START!"/"@ACK#STOP!" 확인, 없으면 재전송(최대 MAX_RETRY회)
 * 장/주차  : 8장 HW 인터럽트 + 9장 타이머 + 14장 LoRa / 과제 10주 + 13주
 * 출처     : survey/TASKS.md 10.png(과제 10주), original_code/CH08/CH08-06_TouchRGB_book.txt,
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2), V-3V3, GND-GND (터치 없으면 HIGH, 터치하면 LOW)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (보드) D4 터치하고 있다가 3초 후 뗌
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *   [터치] 하강에지 → 시작                  [수신] @RGB#START! (RSSI -40)
 *   [송신] @RGB#START!                     색 순환 시작 → RED
 *   [수신] @ACK#START!                     [송신] @ACK#START!
 *   [수신] @COLOR#GREEN!  (원격 LED 색)     색 변경 → GREEN / [송신] @COLOR#GREEN!
 *   [수신] @COLOR#BLUE!   (원격 LED 색)     색 변경 → BLUE  / [송신] @COLOR#BLUE!
 *   [터치] 상승에지 → 정지                  [수신] @RGB#STOP! → LED 꺼짐
 *   [송신] @RGB#STOP!                      [송신] @ACK#STOP!
 *   [수신] @ACK#STOP!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 터치 극성(TOUCH_ACTIVE), ACK 타임아웃/재전송 횟수
 * 원본 대비: 과제 10주는 한 보드(터치+RGB+MQTT) → 여기서는 터치=게이트웨이, RGB+타이머=엔드노드.
 *            ISR은 플래그만, 실제 에지 판정은 loop에서 digitalRead로 (CHANGE 모드)
 * 주의     : LoRa는 반이중 → 엔드노드가 @COLOR 송신 중일 때 보낸 STOP은 유실될 수 있어 ACK/재전송 사용.
 *            더 확실하게 하려면 엔드노드의 REPORT_COLOR를 false로.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define TOUCH_PIN    D4      // 터치스위치 핀 (GPIO2)
#define TOUCH_ACTIVE LOW     // 터치했을 때 핀 레벨 (과제 10주: 터치=하강에지 → LOW). 반대 센서면 HIGH
const unsigned long ACK_TIMEOUT = 1500;  // ACK 대기(ms)
const int MAX_RETRY = 3;                 // 재전송 최대 횟수

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";
volatile boolean touchChanged = false;   // ISR → loop: 터치 상태가 바뀜
boolean touching = false;                // 현재 터치 중으로 처리했는지
String pendingFrame = "";                // ACK 기다리는 프레임
String pendingAck = "";                  // 기다리는 ACK 값 (START/STOP)
unsigned long pendingTime = 0;
int retryCount = 0;

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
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
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// 터치 인터럽트 서비스 루틴 (CHANGE: 하강·상승 둘 다) — 플래그만
void IRAM_ATTR touchOccur() {
  touchChanged = true;
}

// START/STOP 송신 + ACK 대기 등록
void sendRgb(String val) {
  pendingFrame = makeFrame("RGB", val);
  pendingAck = val;
  retryCount = 0;
  loraSend(PEER_ADDRESS, pendingFrame);
  pendingTime = millis();
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(TOUCH_PIN, INPUT);
  // 하강에지(터치)와 상승에지(뗌) 모두 → CHANGE
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchOccur, CHANGE);
  Serial.println("터치하고 있는 동안 원격 RGB 색 순환, 떼면 꺼짐");
}

void loop() {
  // 1) 터치 상태 변화 처리 (실제 레벨을 읽어 하강/상승 판정)
  if (touchChanged) {
    touchChanged = false;
    delay(20);                                   // 에지 직후 안정화 (loop라서 delay 가능)
    boolean nowTouch = (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE);
    if (nowTouch && !touching) {
      touching = true;
      Serial.println("[터치] 하강에지 → 시작");
      sendRgb("START");
    } else if (!nowTouch && touching) {
      touching = false;
      Serial.println("[터치] 상승에지 → 정지");
      sendRgb("STOP");
    }
  }

  // 2) LoRa 수신: ACK / 색 보고
  String rx = loraReceive();
  if (rx.length() > 0 && parseFrame(rx)) {
    if (frameCmd == "ACK") {
      Serial.println("[수신] " + rx);
      if (frameVal == pendingAck) pendingFrame = "";      // 기다리던 확인 도착
    } else if (frameCmd == "COLOR") {
      Serial.println("[수신] " + rx + "  (원격 LED 색: " + frameVal + ")");
    } else {
      Serial.println("[수신] " + rx);
    }
  }

  // 3) ACK 타임아웃 → 재전송
  if (pendingFrame.length() > 0 && millis() - pendingTime > ACK_TIMEOUT) {
    if (retryCount < MAX_RETRY) {
      retryCount++;
      Serial.println("[타임아웃] 재전송 " + String(retryCount) + "회");
      loraSend(PEER_ADDRESS, pendingFrame);
      pendingTime = millis();
    } else {
      Serial.println("[타임아웃] 응답 없음 → 포기: " + pendingFrame);
      pendingFrame = "";
    }
  }
}
