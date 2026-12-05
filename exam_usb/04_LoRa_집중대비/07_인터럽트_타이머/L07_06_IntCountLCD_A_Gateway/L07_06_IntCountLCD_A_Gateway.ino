/*
 * ==================================================================
 * 코드명   : L07_06_IntCountLCD_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 8-4 attachInterrupt + 실험 14-3 LoRa 구조 결합)
 * 구현 기능: D4 터치 하드웨어 인터럽트 횟수를 세어 "@INT#횟수!" 로 엔드노드(115)에 전송 →
 *            엔드노드 LCD에 표시. 엔드노드에서 reset 하면 "@RESET#0!" 수신 → 카운트 0, "@ACK#RESET!" 회신
 * 장/주차  : 8장 HW 인터럽트 + 10장 LCD + 14장 LoRa / 9주·11주·13주
 * 출처     : original_code/CH08/CH08-06_TouchRGB_book.txt (touchOccur ISR, touchInputNum),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 또는 버튼/PIR 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치 S-D4(GPIO2), V-3V3, GND-GND (터치 시 LOW → FALLING)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (보드) D4 터치  /  (시리얼) reset
 * 예상 출력:
 *   [A 모니터]                            [B 모니터 / B LCD]
 *   [인터럽트] 횟수 1                       [수신] @INT#1! (RSSI -40)
 *   [송신] @INT#1!                         LCD: "INT COUNT: 1" / "RSSI-40 SNR11"
 *   [인터럽트] 횟수 2                       [수신] @INT#2! ...  LCD: "INT COUNT: 2"
 *   [송신] @INT#2!                         > reset
 *   [수신] @RESET#0! → 카운트 0             [송신] @RESET#0!  LCD: "INT COUNT: 0"
 *   [송신] @ACK#RESET!                     [수신] @ACK#RESET! → 게이트웨이 초기화 확인
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 인터럽트 핀/모드, 디바운스
 * 원본 대비: 교재 touchOccur는 4에서 0으로 순환 → 여기서는 계속 증가(LCD에 누적 표시)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define touchSensorPin D4    // 터치센서 핀 (교재 변수명, GPIO2)
#define INT_MODE  FALLING    // FALLING(터치 순간) / RISING(뗄 때, PIR) / CHANGE
const unsigned long DEBOUNCE_MS = 200;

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
volatile int touchInputNum = 0;          // 터치 입력 횟수 (교재 변수명)
volatile boolean touchFlag = false;      // 새 입력 있음
volatile unsigned long lastTouchTime = 0;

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

// 인터럽트 서비스 루틴 (교재 touchOccur) — 횟수·플래그만
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;
  lastTouchTime = now;
  touchInputNum++;
  touchFlag = true;
}

// 카운트 0으로 (ISR과 충돌 방지)
void resetCount() {
  noInterrupts();
  touchInputNum = 0;
  touchFlag = false;
  interrupts();
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(touchSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, INT_MODE);
  Serial.println("터치 횟수를 엔드노드 LCD로 전송 (reset 입력 시 0)");
}

void loop() {
  // 1) 인터럽트 → loop에서 송신
  if (touchFlag) {
    touchFlag = false;
    int n = touchInputNum;
    Serial.println("[인터럽트] 횟수 " + String(n));
    loraSend(PEER_ADDRESS, makeFrame("INT", String(n)));
  }

  // 2) 엔드노드의 reset 요청
  String rx = loraReceive();
  if (rx.length() > 0 && parseFrame(rx)) {
    if (frameCmd == "RESET") {
      resetCount();
      Serial.println("[수신] " + rx + " → 카운트 0");
      loraSend(PEER_ADDRESS, makeFrame("ACK", "RESET"));
    } else {
      Serial.println("[수신] " + rx);
    }
  }

  // 3) 게이트웨이에서도 reset 가능
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      resetCount();
      Serial.println("카운트 0");
      loraSend(PEER_ADDRESS, makeFrame("INT", "0"));
    }
  }
}
