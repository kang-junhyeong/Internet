/*
 * ==================================================================
 * 코드명   : L05_13_Threshold_B_EndNode
 * 분류     : [자체] LoRa 임계값 원격 설정 + 엔드노드 자체 판단(LED/RGB) + 경보 보고
 * 구현 기능: 엔드노드(115). CHECK_INTERVAL(2초)마다 DHT22 온도를 기준온도(threshold)와 비교
 *              온도 > 기준 → RGB 빨강 + 온보드 LED ON,  정상 → RGB 초록 + 온보드 LED OFF,  DHT 오류 → RGB 파랑
 *            상태가 바뀔 때만 A로 보고: "@ALARM#29.1!"(초과) / "@NORMAL#27.5!"(복귀) / "@ERR#DHT!"
 *            A 명령: "@SET#28!" → 기준 변경 후 "@TH#28.0!" 회신 / "@GET#TH!" → "@TH#28.0!" /
 *                    "@GET#TEMP!" → "@TEMP#24.5!" / "@GET#STATUS!" → "@STATUS#24.5,28.0,NORMAL!"
 * 장/주차  : 14장 LoRa + 6장 DHT22 + 4장 RGB / 14주
 * 출처     : 자체 제작 (근거: CH14-05_TxBiDirection_book.txt, CH06-04_DHT22_SerialMonitor_book.txt,
 *            CH05-03_Touch_RGB_SerialEdge_book.txt(RGBLED_Display), LORA_PROTOCOL.md §5)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(캐소드 공통)+저항 3 (짝: L05_13_Threshold_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 DATA-D7(GPIO13) / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통-GND (LoRa 단독 결합 표준)
 *            온보드 LED D4(LOW=켜짐)   ※ LCD도 달면 RGB를 D7/D8/D3, DHT를 D0로 (LORA_PROTOCOL §5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터에서 "TH 30" 입력해도 기준 변경
 * 입력 예시: [A 모니터] TH 28   /   TEMP   /   STATUS
 * 예상 출력: [B 모니터] [수신] @SET#28! (from 116, RSSI -40)   → 기준온도 28.0 C, [송신] @TH#28.0!
 *                       DHT 측정: T=28.4C H=40.1%  → 28.4 > 28.0 초과! RGB 빨강
 *                       [송신] @ALARM#28.4!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 기준온도 초기값, 검사 주기, 히스테리시스, 핀
 * 원본 대비: 자체 제작 (교재 RGBLED_Display() 함수 형식 사용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
#define DHT_PIN     D7       // DHT22 DATA (LCD+RGB(D7/D8/D3)이면 D4 — D0은 DHT 불가)
#define DHTType     DHT22
const unsigned long DHT_MIN_INTERVAL = 2000;
float threshold = 28.0;                   // 기준온도(°C) 초기값 — A에서 "TH 값"으로 변경
const unsigned long CHECK_INTERVAL = 2000; // 비교 주기(ms), 2000 이상
const float HYST = 0.0;                   // 히스테리시스(°C): 0.5면 기준-0.5 아래로 내려가야 정상 복귀
const int rLedPin = D1;                   // RGB 빨강 (교재 변수명)
const int gLedPin = D2;                   // RGB 초록
const int bLedPin = D3;                   // RGB 파랑
#define ALARM_LED    LED_BUILTIN          // 온보드 LED (D4)
#define ALARM_LED_ON LOW                  // 부논리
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
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}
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

int state = -1;              // -1=미정, 0=정상, 1=초과(경보), 2=DHT 오류
unsigned long lastTime = 0;  // 마지막 비교 시각

// RGB LED 표시 (교재 형식: 0 끄기, 1 빨강, 2 초록, 3 파랑)
void RGBLED_Display(int Num) {
  digitalWrite(rLedPin, Num == 1 ? HIGH : LOW);
  digitalWrite(gLedPin, Num == 2 ? HIGH : LOW);
  digitalWrite(bLedPin, Num == 3 ? HIGH : LOW);
}

// 숫자 문자열인지 검사 ("28", "-3.5", "27.5")
bool isNumber(String s) {
  s.trim();
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (!(isDigit(c) || c == '.' || (c == '-' && i == 0))) return false;
  }
  return true;
}

// 상태 이름
String stateName() {
  if (state == 1) return "ALARM";
  if (state == 2) return "DHTERR";
  return "NORMAL";
}

// 온도 비교 → LED/RGB 구동, 상태가 바뀌면 A에 보고
void checkTemperature() {
  int newState;
  if (!updateDHT()) {
    newState = 2;
  } else if (dhtTemp > threshold) {
    newState = 1;
  } else if (state == 1 && dhtTemp > threshold - HYST) {
    newState = 1;                                   // 히스테리시스 구간: 경보 유지
  } else {
    newState = 0;
  }

  if (newState == 1) { RGBLED_Display(1); digitalWrite(ALARM_LED, ALARM_LED_ON); }
  if (newState == 0) { RGBLED_Display(2); digitalWrite(ALARM_LED, !ALARM_LED_ON); }
  if (newState == 2) { RGBLED_Display(3); digitalWrite(ALARM_LED, !ALARM_LED_ON); }

  if (newState != state) {                          // 상태 변화 시에만 보고
    state = newState;
    if (state == 1) {
      Serial.println(String(dhtTemp, 1) + " > " + String(threshold, 1) + " 초과! RGB 빨강");
      loraSend(PEER_ADDRESS, makeFrame("ALARM", String(dhtTemp, 1)));
    } else if (state == 0) {
      Serial.println("정상 (" + String(dhtTemp, 1) + " <= " + String(threshold, 1) + ") RGB 초록");
      loraSend(PEER_ADDRESS, makeFrame("NORMAL", String(dhtTemp, 1)));
    } else {
      loraSend(PEER_ADDRESS, dhtErrFrame());
    }
  }
}

// 명령 처리 → 회신 프레임
String makeReply(String item) {
  if (item == "SET" || item == "TH") {
    if (item == "SET") {
      if (!isNumber(frameVal)) return makeFrame("ERR", "BADVAL");
      threshold = frameVal.toFloat();
      Serial.println("기준온도 " + String(threshold, 1) + " C");
      state = -1;                                   // 다음 검사에서 현재 상태를 다시 보고
    }
    return makeFrame("TH", String(threshold, 1));
  }
  if (item == "TEMP") {
    if (!updateDHT()) return dhtErrFrame();
    return makeFrame("TEMP", String(dhtTemp, 1));
  }
  if (item == "STATUS") {
    String t = updateDHT() ? String(dhtTemp, 1) : "-";
    return makeFrame("STATUS", t + "," + String(threshold, 1) + "," + stateName());
  }
  return makeFrame("ERR", "UNKNOWN");
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(ALARM_LED, OUTPUT);
  RGBLED_Display(0);
  digitalWrite(ALARM_LED, !ALARM_LED_ON);
  loraSetup();
  dht.begin();
  Serial.println("L05_13 B: 기준온도 " + String(threshold, 1) + " C, " + String(CHECK_INTERVAL / 1000) + "초마다 비교");
}

void loop() {
  if (millis() - lastTime >= CHECK_INTERVAL) {
    lastTime = millis();
    checkTemperature();
  }

  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    loraSend(PEER_ADDRESS, makeReply(requestItem(rx)));
  }

  if (Serial.available()) {          // B 모니터에서 "TH 30" → 로컬 기준 변경
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.startsWith("TH ")) {
      frameVal = cmd.substring(3);
      Serial.println("[로컬] " + makeReply("SET"));
    }
  }
}
