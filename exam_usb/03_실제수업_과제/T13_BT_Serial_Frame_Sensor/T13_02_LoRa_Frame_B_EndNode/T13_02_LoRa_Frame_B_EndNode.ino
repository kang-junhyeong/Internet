/*
 * ==================================================================
 * 코드명   : T13_02_LoRa_Frame_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 13주(1) 변형: BT 대신 LoRa 로 프레임 수신 (실행측 B: LED + DHT22 + LCD)
 * 구현 기능: LoRa(A 보드)와 시리얼 모니터 양쪽에서 "!센서명@값#" 프레임을 받아 같은 함수로 처리
 *            !LED@ON#/!LED@OFF# → LED, !LEDPWM@0~1023# → 밝기, !GET@dhtTEMP#/!GET@dhtHUMI# → !dhtTEMP@26.3# 응답
 *            LoRa 로 온 명령은 A 에게 회신(LED/LEDPWM 은 !ACK@LED#, 오류는 !ERR@코드#), 시리얼로 온 명령은 시리얼에 출력
 *            LCD 1행 "SENSOR: 이름", 2행 "VALUE : 값" (9열부터, 과제 13주 그림과 같은 칸)
 * 장/주차  : 14장 LoRa + 12~13장 프레임 + 6장 DHT22 + 10장 LCD / 과제 13주(1) 변형
 * 출처     : survey/TASKS.md 13.png, LORA_PROTOCOL.md §3·§4·§5("LoRa + I2C LCD": 외부 LED D7),
 *            T13_01_BT_Serial_Frame_LCD (프레임 파서·LCD 표시), original_code/CH14 sendData()
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 저항, DHT22 1, I2C LCD 16x2 1   (상대 보드: T13_02_LoRa_Frame_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD SCL-D1, SDA-D2 / LED D7(GPIO13)-저항-GND (D5 는 LoRa 라 LED 를 D7 로 이동)
 *            DHT22 DATA-D3(GPIO0) (D7 은 LED. D3 는 부팅 시 HIGH 필요 — DHT22 풀업으로 OK. 안 되면 D4 — D0은 DHT 불가, 검수 수정)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115(B) / 상대 116(A) / NETWORKID 6
 * 메시지   : A→B "!LED@ON#" 등   /   B→A "!ACK@LED#", "!ACK@LEDPWM#", "!dhtTEMP@26.3#", "!dhtHUMI@40.1#", "!ERR@코드#"
 * 입력 예시/예상 출력:
 *   [LoRa] !GET@dhtHUMI# → [송신] !dhtHUMI@40.1#            LCD: SENSOR: dhtHUMI / VALUE : 40%
 *   [LoRa] !LEDPWM@300#  → PWM 300 / [송신] !ACK@LEDPWM#     LCD: SENSOR: LEDPWM  / VALUE : 300
 *   [Serial] !LED@ON#    → LED ON (시리얼 직접 테스트, LoRa 송신 없음)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 핀, 프레임 문자, 소수 자리
 *            [시험 수정 구간: 명령 처리] → 센서명 추가
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define LED_PIN D7           // LED (PWM, GPIO13)
#define DHTPIN  D3           // DHT22 DATA (GPIO0)
#define DHTTYPE DHT22        // 센서 종류
#define lcdAddress 0x27      // LCD 주소 (안 되면 0x3F)
const int PWM_MAX = 1023;    // LEDPWM 최대값
const char START_CH = '!';   // 시작문자
const char SEP_CH   = '@';   // 구분자
const char END_CH   = '#';   // 종료문자
const int REPLY_DECIMALS = 1;// 응답 소수 자리
const int LCD_DECIMALS = 0;  // LCD 소수 자리 (과제 그림 "26°C")
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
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
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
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
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== LoRa 공통 코드 블록 끝 =====

#include <LiquidCrystal_I2C.h>
#include <DHT.h>
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

const int SRC_SERIAL = 0;        // 시리얼 모니터에서 온 프레임
const int SRC_LORA = 1;          // LoRa(A 보드)에서 온 프레임
const unsigned int MAX_LEN = 40; // 프레임 내용 최대 길이
String serBuf = "";  bool serIn = false;    // 시리얼용 버퍼/상태
String loraBuf = ""; bool loraIn = false;   // LoRa 용 버퍼/상태

// 출처 이름
String srcName(int src) {
  return (src == SRC_LORA) ? "LoRa" : "Serial";
}

// LCD: 1행 "SENSOR: 이름", 2행 "VALUE : 값" (9열부터)
void lcdShow(String name, String value) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SENSOR: ");
  lcd.setCursor(8, 0);
  lcd.print(name.substring(0, 8));
  lcd.setCursor(0, 1);
  lcd.print("VALUE : ");
  lcd.setCursor(8, 1);
  lcd.print(value.substring(0, 8));
}

// 보낸 쪽으로 응답 (LoRa → A 에게 송신 / Serial → 모니터 출력)
void sendTo(int src, String msg) {
  if (src == SRC_LORA) loraSend(PEER_ADDRESS, msg);
  else Serial.println("        → 응답 " + msg);
}

// 무효 프레임 처리
void reportInvalid(int src, String what, String reason, String code) {
  Serial.println("[무효] (" + srcName(src) + ") " + what + " : " + reason);
  sendTo(src, String(START_CH) + "ERR" + SEP_CH + code + END_CH);
  lcdShow("ERR", code);
}

// 0 이상 정수 문자열인지
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// GET 처리: DHT22 읽기 → 응답 + LCD
void getResponse(int src, String what) {
  float v;
  if (what == "dhtTEMP") v = dht.readTemperature();
  else if (what == "dhtHUMI") v = dht.readHumidity();
  else { reportInvalid(src, "GET@" + what, "GET 대상은 dhtTEMP / dhtHUMI", "GET"); return; }
  if (isnan(v)) {
    Serial.println("[오류] DHT22 읽기 실패 — 배선·풀업·DHTPIN·DHTTYPE 확인");
    sendTo(src, String(START_CH) + what + SEP_CH + "NaN" + END_CH);
    lcdShow(what, "NaN");
    return;
  }
  String lcdVal = String(v, LCD_DECIMALS);
  if (what == "dhtTEMP") { lcdVal += (char)223; lcdVal += "C"; }
  else lcdVal += "%";
  lcdShow(what, lcdVal);
  sendTo(src, String(START_CH) + what + SEP_CH + String(v, REPLY_DECIMALS) + END_CH);
}

// 공통 프레임 처리
void processFrame(String name, String value, int src) {
  Serial.print("[" + srcName(src) + "] " + String(START_CH) + name + SEP_CH + value + END_CH);
  // ===== [시험 수정 구간: 명령 처리] =====
  if (name == "LED") {
    if (value == "ON" || value == "OFF") {
      digitalWrite(LED_PIN, value == "ON" ? HIGH : LOW);
      Serial.println(" → LED " + value);
      lcdShow(name, value);
      sendTo(src, String(START_CH) + "ACK" + SEP_CH + name + END_CH);
    }
    else { Serial.println(); reportInvalid(src, name + "@" + value, "LED 값은 ON / OFF", "LED"); }
  }
  else if (name == "LEDPWM") {
    if (!isNumber(value) || value.toInt() > PWM_MAX) {
      Serial.println();
      reportInvalid(src, name + "@" + value, "LEDPWM 값은 0~" + String(PWM_MAX), "LEDPWM");
      return;
    }
    analogWrite(LED_PIN, value.toInt());
    Serial.println(" → PWM " + value);
    lcdShow(name, value);
    sendTo(src, String(START_CH) + "ACK" + SEP_CH + name + END_CH);
  }
  else if (name == "GET") {
    Serial.println();
    getResponse(src, value);
  }
  else {
    Serial.println();
    reportInvalid(src, name + "@" + value, "알 수 없는 센서명", "NAME");
  }
  // ===== [명령 처리 끝] =====
}

// "이름@값" 분리
void handleBody(String body, int src) {
  int sep = body.indexOf(SEP_CH);
  String whole = String(START_CH) + body + END_CH;
  if (sep <= 0 || sep == (int)body.length() - 1) { reportInvalid(src, whole, "형식은 !이름@값#", "FORMAT"); return; }
  String name = body.substring(0, sep);
  String value = body.substring(sep + 1);
  name.trim();
  value.trim();
  processFrame(name, value, src);
}

// 문자 단위 파서 ('!' 시작 → '#' 완성)
void feedChar(char c, String &buf, bool &inFrame, int src) {
  if (c == START_CH) { inFrame = true; buf = ""; }
  else if (c == '\r' || c == '\n') {
    if (inFrame && buf.length() > 0) reportInvalid(src, String(START_CH) + buf, "종료문자 '#' 없음", "FORMAT");
    inFrame = false; buf = "";
  }
  else if (!inFrame) { }
  else if (c == END_CH) { inFrame = false; handleBody(buf, src); buf = ""; }
  else {
    buf += c;
    if (buf.length() > MAX_LEN) { reportInvalid(src, String(START_CH) + "...", "프레임이 너무 김", "LENGTH"); inFrame = false; buf = ""; }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  analogWriteRange(PWM_MAX);   // PWM 0~1023 (코어 3.x 기본 255)
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcdShow("READY", "LoRa B");
  delay(100);
  Serial.println();
  loraSetup();
  Serial.println("B(" + String(MY_ADDRESS) + ") 준비. LoRa·시리얼 프레임 모두 처리");
}

void loop() {
  // 1) LoRa 로 온 프레임 (페이로드 하나 = 한 줄)
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    for (unsigned int i = 0; i < rx.length(); i++) feedChar(rx.charAt(i), loraBuf, loraIn, SRC_LORA);
    feedChar('\n', loraBuf, loraIn, SRC_LORA);   // 페이로드 끝 = 줄 끝
  }
  // 2) 시리얼 모니터 프레임 (직접 테스트)
  while (Serial.available()) {
    feedChar((char)Serial.read(), serBuf, serIn, SRC_SERIAL);
  }
}
