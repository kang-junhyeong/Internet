/*
 * ==================================================================
 * 코드명   : S05_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET05 문제 1 (B 보드 = 센서 노드)
 * 구현 기능: 주기(기본 5초)마다 DHT22 온습도 + 가변저항(A0) 값을 "SEQ=n,T=24.5,H=40.1,POT=512" 로 A(501)에 전송
 *            A 명령 처리: "SET PERIOD=n"(2~60) → 주기 변경 + "ACK PERIOD=n" (범위 밖 "ERR PERIOD")
 *                         "STOP" → 전송 정지 + "ACK STOP" / "START" → 재시작 + "ACK START" / "NOW" → 즉시 1회 전송
 *            DHT22 실패 시 T=ERR,H=ERR 로 전송 (POT 는 계속)
 * 장/주차  : 14장 LoRa / 13주 + 6장 아날로그 입력·DHT22 / 6주
 * 출처     : 자체 작성 — SET05/PROBLEM.md, LORA_PROTOCOL.md §3, 교수님 sendData()/AT 순서, DHT 교재 실험 6-2·14-3
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, 가변저항 10kΩ 1   (상대 보드: S05_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / 가변저항 가운데-A0, 양끝-3V3/GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 502 / 상대 501 / NETWORKID 6 / 920.9MHz
 * 입력 예시/예상 출력:
 *   [B 모니터] [송신] SEQ=1,T=24.5,H=40.1,POT=512      (5초마다)
 *              [수신] SET PERIOD=10 → 주기 = 10초 → [송신] ACK PERIOD=10
 *              [수신] STOP → 전송 정지 → [송신] ACK STOP
 *   B 모니터에서 직접 NOW / STOP / START / SET PERIOD=3 입력해도 같은 처리(회신은 A로 전송)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 기본 주기, DHTPin, 메시지 키 이름
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   502     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 501     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6
#define DHTPin  13           // D7(GPIO13)
#define DHTType DHT22
#define POT_PIN A0
int periodSec = 5;           // 기본 전송 주기(초)
const int PERIOD_MIN = 2;
const int PERIOD_MAX = 60;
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


#include <DHT.h>
DHT dht(DHTPin, DHTType);

long seqNum = 0;                 // 전송 번호
bool sending = true;             // 주기 전송 중인지
unsigned long lastTime = 0;      // 마지막 전송 시각

// 텔레메트리 1회 전송
void sendTelemetry() {
  seqNum++;
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int pot = analogRead(POT_PIN);
  String tStr = isnan(t) ? "ERR" : String(t, 1);
  String hStr = isnan(h) ? "ERR" : String(h, 1);
  loraSend(PEER_ADDRESS, "SEQ=" + String(seqNum) + ",T=" + tStr + ",H=" + hStr + ",POT=" + String(pot));
}

// ===== [시험 수정 구간: 명령 처리] =====
// A 명령 처리 (LoRa 수신 / B 모니터 입력 공통)
void processCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.startsWith("SET PERIOD=")) {
    int p = cmd.substring(11).toInt();
    if (p < PERIOD_MIN || p > PERIOD_MAX) {
      Serial.println("주기 범위 오류: " + String(p));
      loraSend(PEER_ADDRESS, "ERR PERIOD");
      return;
    }
    periodSec = p;
    lastTime = millis();                      // 새 주기로 다시 셈
    Serial.println("주기 = " + String(periodSec) + "초");
    loraSend(PEER_ADDRESS, "ACK PERIOD=" + String(periodSec));
  } else if (cmd == "STOP") {
    sending = false;
    Serial.println("전송 정지");
    loraSend(PEER_ADDRESS, "ACK STOP");
  } else if (cmd == "START") {
    sending = true;
    lastTime = millis();
    Serial.println("전송 시작");
    loraSend(PEER_ADDRESS, "ACK START");
  } else if (cmd == "NOW") {
    sendTelemetry();
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  dht.begin();
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[B] " + String(periodSec) + "초마다 전송 시작");
  lastTime = millis();
}

void loop() {
  // 1) A 명령 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    processCommand(rx);
  }

  // 2) B 모니터 직접 입력 (테스트용)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) processCommand(cmd);
  }

  // 3) 주기 전송
  if (sending && millis() - lastTime >= (unsigned long)periodSec * 1000UL) {
    lastTime = millis();
    sendTelemetry();
  }
}
