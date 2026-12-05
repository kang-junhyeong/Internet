/*
 * ==================================================================
 * 코드명   : S02_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET02 문제 1 (게이트웨이)  ※ 과제 14주(1) 변형
 * 구현 기능: 게이트웨이(주소 2002) — 터치스위치 HIGH→LOW(터치)마다 카운트 1 증가 → "COUNT=n" 을 엔드노드(2001)로 전송
 *            ① 엔드노드가 "ACK=n" 회신 → "[ACK] n" 출력, 3초 안에 없으면 "NO ACK"
 *            ② 엔드노드에서 "RESET" 수신 → 카운트 0 + "[RESET] by EndNode" 출력
 *            ③ 게이트웨이 시리얼에 reset 입력 → 카운트 0 + "RESET" 을 엔드노드로 전송 (양방향 reset)
 * 장/주차  : 14장 LoRa / 13주 + 5장 디지털 입력(터치, 에지 검출) / 5주
 * 출처     : 자체 작성 — SET02/PROBLEM.md, task/14.png(과제 14주(1)) 요구 변형, LORA_PROTOCOL.md §3,
 *            교수님 sendData()/AT 설정 순서(교재 실험 14-3), 터치 변수명(lastTouch/currentTouch)은 강의 5주 코드
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1   (상대 보드: S02_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치스위치 S-D4(GPIO2), V-3V3, G-GND  (터치=LOW, 리셋 순간 터치 금지 — D4 부팅 핀)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(NL)  (과제 원문 지정)
 * 주소     : 이 보드 2002 / 상대 2001 / NETWORKID 7 / 920.9MHz
 * 메시지   : GW→EN "COUNT=n", "RESET" / EN→GW "ACK=n", "RESET"
 * 입력 예시/예상 출력:
 *   (터치)  [GW 모니터] [TOUCH] COUNT=1           [EN 모니터] [수신] COUNT=1 (RSSI -38)
 *                       [송신] COUNT=1                        COUNT=1 COLOR=RED
 *                       [수신] ACK=1                          [송신] ACK=1
 *                       [ACK] 1                               [EN LCD] "COUNT: 1" / "COLOR: RED"
 *   (EN에서 reset) [GW] [수신] RESET → [RESET] by EndNode (COUNT=0)
 *   (GW에서 reset) [GW] [RESET] by Gateway (COUNT=0) / [송신] RESET → [EN] [RESET] by Gateway, LCD 0 / LED OFF
 *   (EN 꺼짐) NO ACK
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소 2개(전화번호 끝 4자리 / +1), NETWORK_ID(6/7/8), TOUCH_PIN, 디바운스 시간
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   2002    // 게이트웨이 주소 (엔드노드 + 1)
#define PEER_ADDRESS 2001    // 엔드노드 주소
#define NETWORK_ID   7       // 두 보드 동일 (과제: 6, 7, 8 중)
#define TOUCH_PIN    D4      // 터치스위치 S (터치=LOW)
const unsigned long DEBOUNCE_MS = 50;      // 터치 떨림 무시 시간(ms)
const unsigned long ACK_TIMEOUT = 3000;    // ACK 대기 시간(ms)
// ===== [수정 구간 끝] =====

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

// 상대에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄에서 데이터만 꺼냄 (길이 필드 사용). +RCV가 아니면 ""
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


int touchInputNum = 0;           // 터치 횟수 (카운트)
int lastTouch = HIGH;            // 이전 터치 상태 (HIGH=안 누름)
int currentTouch = HIGH;         // 현재 터치 상태
unsigned long lastChange = 0;    // 마지막 상태 변화 시각 (디바운스)
bool waitingAck = false;         // ACK 대기 중인지
unsigned long sendTime = 0;      // COUNT 보낸 시각

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[GW] 터치하면 COUNT 전송, reset 입력 시 카운트 초기화");
}

void loop() {
  // 1) 터치 하강 에지(HIGH→LOW) 검출 → 카운트 전송
  currentTouch = digitalRead(TOUCH_PIN);
  if (currentTouch != lastTouch && millis() - lastChange > DEBOUNCE_MS) {
    lastChange = millis();
    if (lastTouch == HIGH && currentTouch == LOW) {   // 터치 순간
      touchInputNum++;
      Serial.println("[TOUCH] COUNT=" + String(touchInputNum));
      loraSend(PEER_ADDRESS, "COUNT=" + String(touchInputNum));
      waitingAck = true;
      sendTime = millis();
    }
    lastTouch = currentTouch;
  }

  // 2) LoRa 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 3) 게이트웨이 시리얼 reset
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "reset") {
      touchInputNum = 0;
      waitingAck = false;
      Serial.println("[RESET] by Gateway (COUNT=0)");
      loraSend(PEER_ADDRESS, "RESET");
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 명령: " + cmd + " (reset 만 가능)");
    }
  }

  // 4) ACK 타임아웃
  if (waitingAck && millis() - sendTime > ACK_TIMEOUT) {
    waitingAck = false;
    Serial.println("NO ACK");
  }
}

// ===== [시험 수정 구간: 수신 처리] =====
// 엔드노드에서 온 메시지 처리: ACK=n / RESET
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("ACK=")) {
    waitingAck = false;
    Serial.println("[ACK] " + rx.substring(4));
  } else if (rx == "RESET") {
    touchInputNum = 0;
    waitingAck = false;
    Serial.println("[RESET] by EndNode (COUNT=0)");
  }
}
// ===== [수정 구간 끝] =====
