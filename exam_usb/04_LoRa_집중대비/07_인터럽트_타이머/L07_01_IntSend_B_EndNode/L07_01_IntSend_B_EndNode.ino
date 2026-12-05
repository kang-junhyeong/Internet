/*
 * ==================================================================
 * 코드명   : L07_01_IntSend_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 14-3 엔드노드 구조 기반)
 * 구현 기능: 게이트웨이(116)가 인터럽트 발생 시 보낸 "@INT#카운트!" 수신 →
 *            카운트·RSSI 출력, 받을 때마다 LED 토글 (카운트 0 수신 시 LED 끔)
 * 장/주차  : 8장 하드웨어 인터럽트 + 14장 LoRa / 9주·13주
 * 출처     : original_code/CH14/CH14-05_TxBiDirection_book.txt (sendData, 수신 구조, 온보드 LED 부논리)
 * 준비 부품: NodeMCU 1, RYLR896 1 (LED는 온보드 LED 사용, 외부 LED 선택)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LED: 온보드 LED D4(GPIO2, 부논리). 외부 LED를 쓰려면 LED_PIN D7, LED_ACTIVE_LOW false
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (상대 보드 A에서 D4 터치)
 * 예상 출력:
 *   [A 모니터]                         [B 모니터]
 *   [인터럽트] 1회 발생                  [수신] @INT#1! (from 116, RSSI -42, SNR 11)
 *   [송신] @INT#1!                       인터럽트 카운트 = 1 → LED ON
 *   [인터럽트] 2회 발생                  [수신] @INT#2! (from 116, RSSI -41, SNR 12)
 *   [송신] @INT#2!                       인터럽트 카운트 = 2 → LED OFF
 *   > reset                             [수신] @INT#0! ...  카운트 초기화 → LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED 핀/논리
 * 원본 대비: 교재는 평문 "LED ON" 비교 → 여기서는 프레임 @CMD#VAL! 해석(parseFrame) 사용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

#define LED_PIN        D4    // 온보드 LED(D4). 외부 LED는 D7 권장 (D5/D6은 LoRa)
#define LED_ACTIVE_LOW true  // 온보드 LED는 부논리(LOW=켜짐). 외부 LED면 false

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

boolean ledState = false;    // LED 상태 (true = 켜짐)
String frameCmd = "";        // 해석된 명령 (예: INT)
String frameVal = "";        // 해석된 값 (예: 3)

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

// [자체] 프레임 해석: "@INT#3!" → frameCmd="INT", frameVal="3". 형식이 아니면 false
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

// LED 켜기/끄기 (부논리 처리 포함)
void setLed(boolean on) {
  ledState = on;
  if (LED_ACTIVE_LOW) digitalWrite(LED_PIN, on ? LOW : HIGH);
  else                digitalWrite(LED_PIN, on ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(LED_PIN, OUTPUT);
  setLed(false);             // 시작 시 LED 끄기
  Serial.println("게이트웨이의 @INT#n! 대기 중...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;

  Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ", SNR " + String(rxSNR) + ")");
  if (!parseFrame(rx)) {
    Serial.println("프레임 형식 아님 → 무시");
    return;
  }

  // ===== [시험 수정 구간: 명령 처리] =====
  if (frameCmd == "INT") {
    int count = frameVal.toInt();
    if (count == 0) {
      setLed(false);
      Serial.println("카운트 초기화 → LED OFF");
    } else {
      setLed(!ledState);     // 받을 때마다 토글
      Serial.println("인터럽트 카운트 = " + String(count) + " → LED " + String(ledState ? "ON" : "OFF"));
    }
  }
  // ===== [명령 처리 끝] =====
}
