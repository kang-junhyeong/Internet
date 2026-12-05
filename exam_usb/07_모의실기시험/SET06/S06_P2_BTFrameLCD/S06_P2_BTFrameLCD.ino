/*
 * ==================================================================
 * 코드명   : S06_P2_BTFrameLCD
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET06 문제 2  ※ 과제 13주(1) 변형
 * 구현 기능: 스마트폰(HC-06 블루투스, Serial3)과 시리얼 모니터 양쪽에서 !센서명@값# 프레임 수신 → 실행 + LCD 표시
 *            !LED@ON# / !LED@OFF#   → LED 켜기/끄기
 *            !LEDPWM@0~1023#        → LED 밝기 (범위 밖 !ERR@RANGE#)
 *            !GET@dhtTEMP#          → 응답 !dhtTEMP@24.5#   /  !GET@dhtHUMI# → !dhtHUMI@40.1#
 *            !GET@ALL#              → 응답 !ALL@24.5,40.1#  (변형 추가)
 *            !LCD@문자열#           → LCD 2행에 문자열 표시 (변형 추가, 최대 16자)
 *            LCD: 1행 "SENSOR: 센서명", 2행 "VALUE : 값" (온도는 "24.5" + °C)
 *            응답 프레임은 요청이 온 쪽(시리얼 또는 BT)으로 보냄. 형식 오류 !ERR@FRAME#, 모르는 명령 !ERR@CMD#
 * 장/주차  : 13장 블루투스 / 12주 + 12장 프레임 + 10장 I2C LCD + 6장 DHT22 + 7장 PWM
 * 출처     : 자체 작성 — SET06/PROBLEM.md, task/13.png(과제 13주(1): 프레임 표, LCD 그림, Serial3, 57600),
 *            Serial3(12,13) 은 강의 12주, 구조 참고 02_.../CH13_Bluetooth/_EXTRA_자체제작/CH13_X02
 * 준비 부품: NodeMCU 1, HC-06 1, LED 1 + 220Ω, DHT22 1, I2C 문자 LCD 16x2 1, 스마트폰(BT 시리얼 터미널 앱)
 * 라이브러리: SoftwareSerial(코어 내장), Wire, LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : HC-06 VCC-VIN(5V), GND-GND, TXD-D6(GPIO12), RXD-D7(GPIO13)
 *            LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND (0x27)
 *            LED(+)-220Ω-D5(GPIO14), LED(-)-GND
 *            DHT22 VCC-3V3, DATA-D3(GPIO0), GND-GND  ※ D7은 HC-06 TX → DHT22를 D3으로 이동(풀업 있는 모듈 권장, 부팅 핀)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 아무거나(프레임 문자로 구분) / HC-06 57600 bps (AT+BAUD7 로 미리 설정)
 * BT 설정  : 이름·PIN 은 문제 지정값으로 미리 설정 (CH13_X01_BT_ATRelay_Baud 사용 — 이 스케치는 설정하지 않음)
 * 입력 예시: !LED@ON#  !LEDPWM@300#  !GET@dhtTEMP#  !GET@ALL#  !LCD@HELLO#  (폰 앱에서도 동일)
 * 예상 출력: [SERIAL] !LED@ON#   → LCD "SENSOR: LED" / "VALUE : ON"
 *            [BT] !GET@dhtTEMP#  → BT로 !dhtTEMP@24.5# 응답, LCD "SENSOR: dhtTEMP" / "VALUE : 24.5°C"
 *            [SERIAL] LED@ON     → !ERR@FRAME#
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → BT_BAUD, 핀, 프레임 문자, LCD 주소
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6 ← HC-06 TXD
#define TxPin 13                 // D7 → HC-06 RXD
const long BT_BAUD = 57600;      // 과제 13주: 57600 (공장 기본 9600)
#define LED_PIN D5
#define DHTPin  0                // D3(GPIO0)
#define DHTType DHT22
#define lcdAddress 0x27
#define lcdColumns 16
#define lcdRows    2
#define FRAME_START '!'          // 과제 13주 프레임 !센서명@값#
#define FRAME_SEP   '@'
#define FRAME_END   '#'
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);   // 소프트시리얼 객체명 Serial3 (과제 지정)
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);
DHT dht(DHTPin, DHTType);

#define SRC_SERIAL 0
#define SRC_BT     1
String serialBuf = "";  bool serialIn = false;   // 시리얼 프레임 버퍼
String btBuf = "";      bool btIn = false;       // BT 프레임 버퍼

// 응답 프레임을 요청이 온 쪽으로 전송
void reply(int src, String cmd, String val) {
  String f = String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
  if (src == SRC_BT) Serial3.print(f);
  else Serial.println(f);
  Serial.println("[응답→" + String(src == SRC_BT ? "BT" : "SERIAL") + "] " + f);
}

// LCD 표시: 1행 "SENSOR: 이름", 2행 "VALUE : 값" (degree=true 면 °C 붙임)
void lcdDisplay(String sensor, String value, bool degree) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(("SENSOR: " + sensor).substring(0, lcdColumns));
  lcd.setCursor(0, 1);
  lcd.print(("VALUE : " + value).substring(0, lcdColumns));
  if (degree) {
    lcd.print((char)223);        // LCD 문자표의 '°'
    lcd.print("C");
  }
}

// ===== [시험 수정 구간: 프레임 처리] =====
// 프레임 본문 "센서명@값" 처리
void processFrame(String body, int src) {
  Serial.println("[" + String(src == SRC_BT ? "BT" : "SERIAL") + "] " + String(FRAME_START) + body + String(FRAME_END));
  int sep = body.indexOf(FRAME_SEP);
  if (sep < 1 || sep == (int)body.length() - 1) { reply(src, "ERR", "FRAME"); return; }
  String sensor = body.substring(0, sep);
  String value = body.substring(sep + 1);

  if (sensor == "LED") {
    if (value == "ON") analogWrite(LED_PIN, 1023);
    else if (value == "OFF") analogWrite(LED_PIN, 0);
    else { reply(src, "ERR", "VALUE"); return; }
    lcdDisplay(sensor, value, false);
  } else if (sensor == "LEDPWM") {
    int v = value.toInt();
    if (v == 0 && value != "0") { reply(src, "ERR", "VALUE"); return; }   // 숫자가 아님 (abc)
    if (v < 0 || v > 1023) { reply(src, "ERR", "RANGE"); return; }
    analogWrite(LED_PIN, v);
    lcdDisplay(sensor, String(v), false);
  } else if (sensor == "GET") {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { reply(src, "ERR", "SENSOR"); lcdDisplay(value, "ERROR", false); return; }
    if (value == "dhtTEMP") {
      reply(src, "dhtTEMP", String(t, 1));
      lcdDisplay("dhtTEMP", String(t, 1), true);
    } else if (value == "dhtHUMI") {
      reply(src, "dhtHUMI", String(h, 1));
      lcdDisplay("dhtHUMI", String(h, 1) + "%", false);
    } else if (value == "ALL") {
      reply(src, "ALL", String(t, 1) + "," + String(h, 1));
      lcdDisplay("ALL", String(t, 1) + "C " + String(h, 0) + "%", false);
    } else {
      reply(src, "ERR", "VALUE");
    }
  } else if (sensor == "LCD") {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SENSOR: LCD");
    lcd.setCursor(0, 1);
    lcd.print(value.substring(0, lcdColumns));
  } else {
    reply(src, "ERR", "CMD");
  }
}
// ===== [수정 구간 끝] =====

// 한 글자씩 프레임 수집 ('!' 시작 ~ '#' 끝) — 줄바꿈 없이 보내는 폰 앱도 처리
void feedChar(char c, String &buf, bool &in, int src) {
  if (c == FRAME_START) { buf = ""; in = true; }
  else if (c == FRAME_END && in) { in = false; processFrame(buf, src); }
  else if (in) {
    buf += c;
    if (buf.length() > 40) { in = false; reply(src, "ERR", "FRAME"); }   // 종료 문자 없이 너무 길면 버림
  }
  else if (src == SRC_SERIAL && c != '\r' && c != '\n' && c != ' ') {   // 시리얼: 시작 문자 없이 온 글자
    reply(src, "ERR", "FRAME");
    delay(5);                                                           // 줄의 나머지가 다 도착할 시간
    while (Serial.available()) Serial.read();                           // 나머지 줄 버림 (오류 1번만)
  }
  // BT 에서 시작 문자 없이 온 글자는 조용히 무시 (앱이 보내는 줄바꿈 등)
}

void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  analogWriteRange(1023);
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcdDisplay("READY", "-", false);
  delay(200);
  Serial.println();
  Serial.println("프레임 입력 (예: !LED@ON#  !LEDPWM@300#  !GET@dhtTEMP#  !GET@ALL#  !LCD@HELLO#)");
}

void loop() {
  while (Serial.available()) feedChar((char)Serial.read(), serialBuf, serialIn, SRC_SERIAL);
  while (Serial3.available()) feedChar((char)Serial3.read(), btBuf, btIn, SRC_BT);
}
