/*
 * ==================================================================
 * 코드명   : T06_C_LoRa_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 6주를 MQTT 대신 LoRa로 (B 엔드노드 = DHT22·TMP36 측정 NodeMCU)
 * 구현 기능: A(116)에서 온 명령(대소문자 무시)에 따라 측정 후 회신
 *              dhtTemp     → @dhtTemp#<온도>!
 *              dhtHumi     → @dhtHumi#<습도>!
 *              dhtTempHumi → @dhtTempHumi#<온도>,<습도>!
 *              tmp36Temp   → @tmp36Temp#<TMP36 온도>!  (TMP36_LITERAL=true 면 @dhtHumi# 도 이어서 회신)
 *            DHT 읽기 실패 → @ERR#DHT!, 모르는 명령 → @ERR#UNKNOWN!
 * 장/주차  : 14장 LoRa + 6장 아날로그 입력 / 과제 6주
 * 출처     : survey/TASKS.md 6.png, original_code/CH06 (TMP36 변환식, DHT 읽기), CH14 실험 14-3(DHT 회신 구조),
 *            LORA_PROTOCOL.md §3·§5 (LCD 없음 → DHT22 D7)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, TMP36 1   (짝: T06_C_LoRa_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 DATA-D7(GPIO13), VCC-3V3, GND / TMP36 Vout-A0, 1번-3V3, 3번-GND
 * 시리얼   : 115200 bps (출력만)
 * 입력 예시: (A에서) tmp36Temp
 * 예상 출력:
 *   [A 모니터]                               [B 모니터]
 *   > tmp36Temp                              [수신] tmp36Temp (보낸 주소 116, RSSI -40)
 *   [송신] tmp36Temp                         TMP36 T=23.80
 *   [수신] @tmp36Temp#23.80! (RSSI -41)      [송신] @tmp36Temp#23.80!
 *   [Gauge3 TMP36 온도] 23.80 *C
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, DHT 핀/타입, 명령 문자열, TMP36_LITERAL, VREF
 * 원본 대비: 과제 원문의 MQTT 발행 → LoRa 회신으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int DHTPin = 13;       // D7
#define DHTType DHT22
const int tmp36TempPin = A0;
const float VREF = 3.3;
const String CMD_DHT_TEMP = "dhtTemp";
const String CMD_DHT_HUMI = "dhtHumi";
const String CMD_DHT_TEMPHUMI = "dhtTempHumi";
const String CMD_TMP36_TEMP = "tmp36Temp";
const boolean TMP36_LITERAL = false; // true: 원문 글자 그대로 tmp36Temp 때 DHT 습도도 회신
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

DHT dht(DHTPin, DHTType);

// TMP36 온도 읽기 (교수님 변환식)
float readTmp36() {
  int getTempC = analogRead(tmp36TempPin);
  float voltage = getTempC * VREF / 1023.0;
  return voltage * 100 - 50;
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");

  if (rx.equalsIgnoreCase(CMD_TMP36_TEMP)) {
    float tc = readTmp36();
    Serial.println("TMP36 T=" + String(tc));
    loraSend(PEER_ADDRESS, "@" + CMD_TMP36_TEMP + "#" + String(tc) + "!");
    if (!TMP36_LITERAL) return;
  }

  boolean isT  = rx.equalsIgnoreCase(CMD_DHT_TEMP);
  boolean isH  = rx.equalsIgnoreCase(CMD_DHT_HUMI) || rx.equalsIgnoreCase(CMD_TMP36_TEMP);
  boolean isTH = rx.equalsIgnoreCase(CMD_DHT_TEMPHUMI);
  if (!isT && !isH && !isTH) { Serial.println("알 수 없는 명령"); loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!"); return; }

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("DHT 센서 읽기 실패 !"); loraSend(PEER_ADDRESS, "@ERR#DHT!"); return; }
  Serial.println("DHT22 T=" + String(t) + " H=" + String(h));

  if (isT)       loraSend(PEER_ADDRESS, "@" + CMD_DHT_TEMP + "#" + String(t) + "!");
  else if (isH)  loraSend(PEER_ADDRESS, "@" + CMD_DHT_HUMI + "#" + String(h) + "!");
  else           loraSend(PEER_ADDRESS, "@" + CMD_DHT_TEMPHUMI + "#" + String(t) + "," + String(h) + "!");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  dht.begin();
  loraSetup(); // 주소 115
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
