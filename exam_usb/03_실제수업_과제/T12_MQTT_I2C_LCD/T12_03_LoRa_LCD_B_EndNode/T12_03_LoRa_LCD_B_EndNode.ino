/*
 * ==================================================================
 * 코드명   : T12_03_LoRa_LCD_B_EndNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 12주(1) LoRa 판 (실행측 B: LCD + BH1750 + DHT22)
 * 구현 기능: LoRa(A 보드) 또는 B 시리얼로 받은 "문자열 행(1~2) 열(1~16)" 을 LCD 해당 위치에 표시.
 *            GetLight / GetTemp / GetHumi → 조도 / 온도 / 습도 측정값 표시, clear → 전체 지우기
 *            LoRa 로 온 명령은 A 에게 결과 회신 ("OK LCD 1R 2C : koreatech" / "ERR <이유>")
 * 장/주차  : 14장 LoRa + 10장 I2C(LCD, BH1750) + 6장 DHT22 / 과제 12주(1) 변형
 * 출처     : survey/TASKS.md 12.png, LORA_PROTOCOL.md §3·§5("LoRa + I2C LCD": LCD D1/D2, DHT22 D7),
 *            original_code/CH10 (LCD, wireSensorCtrl), original_code/CH14 sendData(), T12_02 processLcdCommand()
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 16x2 LCD 1, BH1750FVI 1, DHT22 1   (상대 보드: T12_03_LoRa_LCD_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LCD·BH1750 공통 SCL-D1(GPIO5), SDA-D2(GPIO4) (I2C 버스 공유: LCD 0x27, BH1750 0x23 — 주소가 달라 함께 사용 가능)
 *            DHT22 DATA-D7(GPIO13)   → LoRa(D5/D6)·I2C(D1/D2)와 충돌 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115(B) / 상대 116(A) / NETWORKID 6
 * 메시지   : A→B "koreatech 1 2" 등   /   B→A "OK LCD <행>R <열>C : <표시값>" 또는 "ERR <이유>"
 * 입력 예시/예상 출력:
 *   [수신] GetLight 1 0 (from 116, RSSI -40) -> LCD 1R 1C : 312.5lx / [송신] OK LCD 1R 1C : 312.5lx
 *   [수신] koreatech 3 1 -> ROW 1~2 / [송신] ERR ROW 1~2
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, CLEAR_BEFORE, SHOW_UNIT, ZERO_BASED, 핀
 *            [시험 수정 구간: 명령 처리] → 키워드 추가
 * 원본 대비: 해당 없음(자체 작성). 열 0 은 1열로 처리(과제 예 "GetLight 1 0"). LoRa 응답은 영문(ASCII)만 사용.
 * 검증 상태: (검수 수정: setup 에서 BH1750 측정 미리 시작 — 첫 GetLight 0 lx 방지) 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define lcdAddress 0x27               // LCD 주소 (안 되면 0x3F)
#define lcdColumns 16                 // 열의 수
#define lcdRows 2                     // 행의 수
const int DHTPin = 13;                // D7 DHT22 DATA
#define DHTType DHT22                 // DHT 타입
byte lightSensorAddress = 0x23;       // BH1750 주소(ADD=GND)
byte lightSensorCmd = 0x10;           // continuously H-resolution mode
const boolean CLEAR_BEFORE = false;   // true: 표시할 때마다 lcd.clear()
const boolean SHOW_UNIT = true;       // true: lx / °C / % 붙임
const boolean ZERO_BASED = false;     // true: 행 0~1, 열 0~15 형식
const int SPACE_PAD = 2;              // 표시 뒤 덮어쓸 공백 수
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

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);
DHT dht(DHTPin, DHTType);
byte readByte[2];

// 지정된 슬레이브로부터 바이트 수 만큼 읽기 (CH10-07 원문)
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte) {
  Wire.beginTransmission(SensorAddress);
  Wire.write(SensorCmd);
  Wire.endTransmission();
  Wire.requestFrom(SensorAddress, numByte);
  int i = 0;
  while (Wire.available()) {
    *(dataByte + i) = Wire.read();
    i++;
  }
}

// 조도 문자열
String getLightString() {
  readByte[0] = 0; readByte[1] = 0;
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte);
  float lux = (readByte[0] * 256 + readByte[1]) / 1.2;
  return String(lux, 1) + (SHOW_UNIT ? "lx" : "");
}

// 온도 문자열 (LCD 용 '°' = 223)
String getTempString() {
  float t = dht.readTemperature();
  if (isnan(t)) return "Err";
  String s = String(t, 1);
  if (SHOW_UNIT) { s += (char)223; s += "C"; }
  return s;
}

// 습도 문자열
String getHumiString() {
  float h = dht.readHumidity();
  if (isnan(h)) return "Err";
  return String(h, 1) + (SHOW_UNIT ? "%" : "");
}

// "문자열 행 열" 처리 → 성공 "LCD ..." / 실패 이유(영문)
String processLcdCommand(String StringPayload) {
  StringPayload.trim();
  if (StringPayload.length() == 0) return "EMPTY";
  if (StringPayload.equalsIgnoreCase("clear")) {
    lcd.clear();
    return "LCD clear";
  }
  int sndBlank = StringPayload.lastIndexOf(' ');
  int fstBlank = (sndBlank > 0) ? StringPayload.lastIndexOf(' ', sndBlank - 1) : -1;
  if (fstBlank < 1) return "FORMAT (text row col)";
  String text = StringPayload.substring(0, fstBlank);
  String rowStr = StringPayload.substring(fstBlank + 1, sndBlank);
  String colStr = StringPayload.substring(sndBlank + 1);
  text.trim();
  if (rowStr.length() == 0 || colStr.length() == 0 || !isDigit(rowStr.charAt(0)) || !isDigit(colStr.charAt(0)))
    return "FORMAT (row col number)";
  int row = rowStr.toInt();
  int col = colStr.toInt();
  if (ZERO_BASED) { row = row + 1; col = col + 1; }
  if (row == 0) row = 1;
  if (col == 0) col = 1;                              // "GetLight 1 0" → 1열
  if (row > lcdRows) return "ROW 1~" + String(lcdRows);
  if (col > lcdColumns) return "COL 1~" + String(lcdColumns);

  // ===== [시험 수정 구간: 명령 처리] =====
  String showText;
  if (text.equalsIgnoreCase("GetLight")) showText = getLightString();
  else if (text.equalsIgnoreCase("GetTemp")) showText = getTempString();
  else if (text.equalsIgnoreCase("GetHumi")) showText = getHumiString();
  else showText = text;
  // ===== [명령 처리 끝] =====

  int room = lcdColumns - (col - 1);
  String padded = showText;
  for (int i = 0; i < SPACE_PAD; i++) padded += " ";
  if ((int)padded.length() > room) padded = padded.substring(0, room);
  if (CLEAR_BEFORE) lcd.clear();
  lcd.setCursor(col - 1, row - 1);
  lcd.print(padded);
  return "LCD " + String(row) + "R " + String(col) + "C : " + showText;
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  dht.begin();
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte); // 검수 수정: BH1750 연속 측정 미리 시작
  delay(180);              // 첫 측정(H-res 최대 180ms) 대기 → 첫 GetLight 가 0 lx 로 나오는 것 방지
  lcd.init();
  lcd.backlight();
  lcd.print("LoRa LCD (B)");
  delay(100);
  Serial.println();
  loraSetup();
  Serial.println("B(" + String(MY_ADDRESS) + ") 준비. LoRa 또는 시리얼로 '문자열 행 열' 수신");
}

void loop() {
  // 1) A 에서 온 명령 → LCD 표시 → 결과 회신
  String rx = loraReceive();
  if (rx.length() > 0) {
    String result = processLcdCommand(rx);
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ") -> " + result);
    loraSend(PEER_ADDRESS, (result.startsWith("LCD") ? "OK " : "ERR ") + result);
  }

  // 2) B 시리얼 직접 입력 (LoRa 없이 테스트)
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) Serial.println("[Serial] " + s + " -> " + processLcdCommand(s));
  }
}
