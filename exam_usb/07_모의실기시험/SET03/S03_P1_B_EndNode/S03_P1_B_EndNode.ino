/*
 * ==================================================================
 * 코드명   : S03_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET03 문제 1 (B 보드 = 센서 노드)
 * 구현 기능: A(300)에서 온 GET 요청에 센서값 회신
 *            GET TEMP → "TEMP=24.5" / GET HUMI → "HUMI=40.1" / GET ALL → "ALL=24.5,40.1" / GET TMP36 → "TMP36=23.8"
 *            DHT22 실패 → "ERR=SENSOR" / 모르는 항목 → "ERR=CMD"
 *            요청을 처리하는 동안(약 0.3초) 온보드 LED(D4) 켜짐, B 모니터에 "[요청] GET TEMP → TEMP=24.5" 출력
 * 장/주차  : 14장 LoRa / 13주 + 6장 DHT22·TMP36 / 6주
 * 출처     : 자체 작성 — SET03/PROBLEM.md, task/6.png(과제 6주), LORA_PROTOCOL.md §3, 교수님 sendData()/AT 순서,
 *            DHT 사용법 교재 실험 6-2 / 14-3, TMP36 환산 교재 6장
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, TMP36 1   (상대 보드: S03_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / TMP36 가운데-A0, 왼쪽-3V3, 오른쪽-GND (평평한 면 보고)
 *            온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 301 / 상대 300 / NETWORKID 8 / 920.9MHz
 * 입력 예시/예상 출력:
 *   [B 모니터] [수신] GET TEMP (RSSI -42)
 *              [요청] GET TEMP → TEMP=24.5
 *              [송신] TEMP=24.5
 *   B 모니터에 직접 GET ALL 입력 → (전송 없이) [로컬] GET ALL → ALL=24.5,40.1   (센서 확인용)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, DHTPin, 명령 이름
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   301     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 300     // 상대 LoRa 주소 (A)
#define NETWORK_ID   8       // 두 보드 동일
#define DHTPin  13           // D7(GPIO13)
#define DHTType DHT22
#define TMP36_PIN A0
#define LED_PIN LED_BUILTIN  // 온보드 LED D4 (LOW=켜짐)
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

// TMP36 온도(℃) (교재 6장: 10mV/℃, 0.5V=0℃)
float readTMP36() {
  int adc = analogRead(TMP36_PIN);
  float voltage = adc * 3.3 / 1023.0;
  return voltage * 100.0 - 50.0;
}

// ===== [시험 수정 구간: 요청 → 응답 만들기] =====
// "GET 항목" 요청에 대한 응답 문자열 만들기
String makeReply(String req) {
  req.trim();
  req.toUpperCase();
  if (!req.startsWith("GET ")) return "ERR=CMD";
  String item = req.substring(4);
  item.trim();
  if (item == "TMP36") return "TMP36=" + String(readTMP36(), 1);
  if (item != "TEMP" && item != "HUMI" && item != "ALL") return "ERR=CMD";
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) return "ERR=SENSOR";
  if (item == "TEMP") return "TEMP=" + String(t, 1);
  if (item == "HUMI") return "HUMI=" + String(h, 1);
  return "ALL=" + String(t, 1) + "," + String(h, 1);   // 콤마 포함 → A 는 길이 기반 loraReceive 사용
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);   // 끄기 (부논리)
  dht.begin();
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[B] 센서 노드 대기 중 (B 모니터에 GET ... 입력 시 로컬 테스트)");
}

void loop() {
  // 1) A 요청 수신 → 응답
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    digitalWrite(LED_PIN, LOW);              // 요청 표시 LED ON
    String reply = makeReply(rx);
    Serial.println("[요청] " + rx + " → " + reply);
    loraSend(PEER_ADDRESS, reply);
    digitalWrite(LED_PIN, HIGH);             // LED OFF (loraSend 안의 300ms 동안 켜짐)
  }

  // 2) 로컬 테스트 (전송 안 함)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬] " + cmd + " → " + makeReply(cmd));
  }
}
