/*
 * ==================================================================
 * 코드명   : L08_02_SensorCtrl_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 6장 analogRead + 실험 14-3 DHT22 엔드노드 결합)
 * 구현 기능: SEND_MS마다 가변저항(A0)과 DHT22 온도를 읽어 "@SENS#가변저항,온도!" 를 게이트웨이(116)로 송신
 *            → 게이트웨이가 그 값으로 자기 LED 밝기(PWM)·RGB 색을 바꾸고 "@STATE#PWM=..,RGB=..!" 회신 → 출력
 *            (센서는 B, 장치는 A — 보드를 넘나드는 제어 루프)
 * 장/주차  : 6장 아날로그 입력 + 14장 LoRa(DHT22) / 7주·13주
 * 출처     : original_code/CH14/CH14-05_TxBiDirection_book.txt (DHT 읽기, isnan 처리)
 * 준비 부품: NodeMCU 1, RYLR896 1, 가변저항 10kΩ 1, DHT22 1
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            가변저항 양끝-3V3/GND, 가운데-A0  /  DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (가변저항 돌리기, DHT22 손으로 감싸 온도 올리기)
 * 예상 출력:
 *   [B 모니터]                                [A 모니터]
 *   [송신] @SENS#512,24.50!                    [수신] @SENS#512,24.50! (RSSI -40)
 *                                              가변저항 512 → LED PWM 512 / 온도 24.50 → RGB GREEN
 *   [수신] @STATE#PWM=512,RGB=GREEN!           [송신] @STATE#PWM=512,RGB=GREEN!
 *   → 게이트웨이 장치 상태: PWM=512,RGB=GREEN
 *   [송신] @SENS#1023,29.10!                   가변저항 1023 → LED PWM 1023 / 온도 29.10 → RGB RED
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 송신 주기, DHT 사용 여부
 * 원본 대비: 교재 엔드노드는 요청이 와야 응답 → 여기서는 주기적으로 먼저 송신(푸시)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const unsigned long SEND_MS = 3000;   // 송신 주기(ms). 2000 이상 (DHT22는 2초에 1번 읽기)
#define POT_PIN      A0               // 가변저항
#define USE_DHT      true             // DHT22 없으면 false → 온도는 "-" 로 보냄
const int DHTPin = 13;                // D7 DHT22 DATA
#define DHTType DHT22

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include "DHT.h"
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

DHT dht(DHTPin, DHTType);
String frameCmd = "";
String frameVal = "";
unsigned long lastTime = 0;  // 이전 송신 시각 (교재 변수명)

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

void setup() {
  Serial.begin(115200);
  loraSetup();
  if (USE_DHT) {
    pinMode(DHTPin, INPUT);
    dht.begin();
  }
  Serial.println("센서값 주기 송신 시작 (" + String(SEND_MS) + "ms)");
}

void loop() {
  // 1) 주기 송신
  if (millis() - lastTime >= SEND_MS) {
    lastTime = millis();
    int pot = analogRead(POT_PIN);             // 0~1023
    String tempText = "-";
    if (USE_DHT) {
      float temp = dht.readTemperature();
      if (isnan(temp)) {
        Serial.println("DHT 센서 읽기 실패 !");
        tempText = "ERR";
      } else {
        tempText = String(temp, 2);
      }
    }
    loraSend(PEER_ADDRESS, makeFrame("SENS", String(pot) + "," + tempText));
  }

  // 2) 게이트웨이 장치 상태 회신 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    if (parseFrame(rx) && frameCmd == "STATE") {
      Serial.println("→ 게이트웨이 장치 상태: " + frameVal);
    }
  }
}
