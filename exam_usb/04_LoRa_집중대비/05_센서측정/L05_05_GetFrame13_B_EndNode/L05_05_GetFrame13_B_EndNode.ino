/*
 * ==================================================================
 * 코드명   : L05_05_GetFrame13_B_EndNode
 * 분류     : [자체] 과제 13주 프레임(!이름@값#) + 과제 6주 명령(dhtTemp 등)을 LoRa로 옮긴 엔드노드
 * 구현 기능: 엔드노드(115). 요청 → 응답
 *              !GET@dhtTEMP#     → !dhtTEMP@24.5#
 *              !GET@dhtHUMI#     → !dhtHUMI@40.1#
 *              !GET@dhtTEMPHUMI# → !dhtTEMPHUMI@24.5,40.1#   (과제 6주 dhtTempHumi 대응)
 *              !GET@tmp36TEMP#   → !tmp36TEMP@23.1#          (TMP36, A0)
 *            과제 6주 평문 dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp 도 같은 응답. 대소문자 무시.
 *            DHT 실패 → !ERR@DHT#, 범위 밖 → !ERR@DHTRANGE#, 모르는 요청 → !ERR@UNKNOWN#
 * 장/주차  : 14장 LoRa + 과제 13주(1)·6주 / 13~14주
 * 출처     : 자체 제작 (근거: survey/TASKS.md 13.png 표, 6.png 명령 4종, CH06-01_TMP36_book.txt 공식,
 *            CH14-05_TxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, (선택) TMP36 1 (짝: L05_05_GetFrame13_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / TMP36 +Vs-3V3, Vout-A0, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터 입력은 로컬 테스트(송신 안 함)
 * 입력 예시: [A 모니터] !GET@dhtTEMP#   /   !GET@dhtHUMI#   /   dhtTempHumi
 * 예상 출력: [B 모니터] [수신] !GET@dhtTEMP# (from 116, RSSI -40)
 *                       DHT 측정: T=24.5C H=40.1%
 *                       [송신] !dhtTEMP@24.5#
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 프레임 문자(! @ #), 센서 이름 문자열
 * 원본 대비: 자체 제작 (과제 13주는 BT Serial3였음 → LoRa Serial2 + AT+SEND 로 교체)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 응답 보낼 A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '!'      // 과제 13주 시작문자
#define FRAME_SEP   '@'      // 과제 13주 구분자
#define FRAME_END   '#'      // 과제 13주 종료문자
#define DHT_PIN     D7       // DHT22 DATA
#define DHTType     DHT22    // DHT11이면 DHT11
#define TMP36_PIN   A0       // TMP36 Vout
const unsigned long DHT_MIN_INTERVAL = 2000;  // DHT22 최소 측정 간격(ms)
String NAME_GET      = "GET";          // 요청 명령
String NAME_TEMP     = "dhtTEMP";      // 온도 센서명 (과제 표기)
String NAME_HUMI     = "dhtHUMI";      // 습도 센서명 (과제 표기)
String NAME_TEMPHUMI = "dhtTEMPHUMI";  // 온습도 함께 (자체 확장)
String NAME_TMP36    = "tmp36TEMP";    // TMP36 온도 (과제 6주 tmp36Temp)
const int DECIMALS = 1;      // 소수 자릿수 (LCD 예시 "26°C"처럼 정수면 0)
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
// ===== DHT22 도우미 (2초 최소 간격 + NaN/범위 검사) =====
#include "DHT.h"                 // DHT sensor library (Adafruit)
DHT dht(DHT_PIN, DHTType);       // DHT 객체 생성
float dhtTemp = NAN;             // 마지막 온도(°C)
float dhtHumi = NAN;             // 마지막 습도(%)
int dhtStatus = 1;               // 0=정상, 1=읽기 실패(NaN), 2=범위 밖(타입/배선 의심)
unsigned long lastDhtTime = 0;   // 마지막으로 실제 측정한 시각
bool dhtFirst = true;            // 아직 한 번도 안 읽었으면 true

// DHT 측정: DHT_MIN_INTERVAL(2초) 안에 다시 부르면 직전 값을 그대로 사용. 정상이면 true
bool updateDHT() {
  if (dhtFirst || millis() - lastDhtTime >= DHT_MIN_INTERVAL) {
    dhtFirst = false;
    lastDhtTime = millis();
    dhtHumi = dht.readHumidity();      // 습도 읽기
    dhtTemp = dht.readTemperature();   // 온도 읽기
    if (isnan(dhtHumi) || isnan(dhtTemp)) {
      dhtStatus = 1;
      Serial.println("DHT 센서 읽기 실패 ! (배선·3.3V·풀업 확인)");
    } else if (dhtTemp < -40 || dhtTemp > 80 || dhtHumi < 0 || dhtHumi > 100) {
      dhtStatus = 2;                   // DHT22 측정범위 밖 → 비정상값 (예: 140.7°C)
      Serial.println("DHT 비정상값 T=" + String(dhtTemp, 1) + " H=" + String(dhtHumi, 1) + " → DHTType(DHT22/DHT11)·배선 확인");
    } else {
      dhtStatus = 0;
      Serial.println("DHT 측정: T=" + String(dhtTemp, 1) + "C H=" + String(dhtHumi, 1) + "%");
    }
  }
  return dhtStatus == 0;
}

// DHT 오류 응답 프레임: NaN → "@ERR#DHT!", 범위 밖 → "@ERR#DHTRANGE!"
String dhtErrFrame() {
  if (dhtStatus == 2) return makeFrame("ERR", "DHTRANGE");
  return makeFrame("ERR", "DHT");
}
// ===== DHT22 도우미 끝 =====

// TMP36 온도 (교재 실험 6-1 공식: V = adc*3.3/1023, T = V*100 - 50)
float readTMP36() {
  int getTempC = analogRead(TMP36_PIN);
  float voltage = getTempC * 3.3 / 1023.0;
  return voltage * 100 - 50;
}

// 요청 → 응답 프레임 ("!GET@dhtTEMP#" 또는 평문 "dhtTemp")
String makeReply(String rx) {
  rx.trim();
  String item = rx;                                   // 평문(과제 6주)
  if (parseFrame(rx)) {
    if (frameCmd.equalsIgnoreCase(NAME_GET)) item = frameVal;   // !GET@이름#
    else item = frameCmd;
  }
  if (item.equalsIgnoreCase(NAME_TMP36)) {
    return makeFrame(NAME_TMP36, String(readTMP36(), DECIMALS));
  }
  if (item.equalsIgnoreCase(NAME_TEMP) || item.equalsIgnoreCase(NAME_HUMI) || item.equalsIgnoreCase(NAME_TEMPHUMI)) {
    if (!updateDHT()) return dhtErrFrame();           // !ERR@DHT#
    if (item.equalsIgnoreCase(NAME_TEMP)) return makeFrame(NAME_TEMP, String(dhtTemp, DECIMALS));
    if (item.equalsIgnoreCase(NAME_HUMI)) return makeFrame(NAME_HUMI, String(dhtHumi, DECIMALS));
    return makeFrame(NAME_TEMPHUMI, String(dhtTemp, DECIMALS) + "," + String(dhtHumi, DECIMALS));
  }
  return makeFrame("ERR", "UNKNOWN");
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  dht.begin();
  Serial.println("L05_05 B: !GET@dhtTEMP# / !GET@dhtHUMI# / !GET@dhtTEMPHUMI# / !GET@tmp36TEMP# 대기");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    loraSend(PEER_ADDRESS, makeReply(rx));
  }
  if (Serial.available()) {  // 로컬 테스트
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬 테스트] 응답 = " + makeReply(cmd));
  }
}
