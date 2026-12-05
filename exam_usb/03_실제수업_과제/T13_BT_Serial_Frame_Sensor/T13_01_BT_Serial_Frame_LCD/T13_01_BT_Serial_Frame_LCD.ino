/*
 * ==================================================================
 * 코드명   : T13_01_BT_Serial_Frame_LCD
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 13주(1) "스마트 폰과 시리얼 모니터를 사용한 센서 제어" 완성본
 * 구현 기능: 시리얼 모니터(Serial)와 스마트폰 BT(HC-06, SoftwareSerial Serial3, 57600) 양쪽에서 프레임 "!센서명@값#" 수신
 *            !LED@ON# / !LED@OFF#   → LED 켜기/끄기
 *            !LEDPWM@0~1023#        → LED 밝기 PWM (analogWriteRange(1023))
 *            !GET@dhtTEMP#          → 요청 보낸 쪽으로 !dhtTEMP@26.3# 응답
 *            !GET@dhtHUMI#          → 요청 보낸 쪽으로 !dhtHUMI@40.1# 응답
 *            !dhtTEMP@값# / !dhtHUMI@값# 를 받으면(표의 응답 프레임) LCD 에 그대로 표시
 *            LCD 1행 "SENSOR: <센서명>", 2행 "VALUE : <값>" — 센서명/값은 9열부터 (슬라이드 그림과 같은 칸)
 *              예) SENSOR: dhtTEMP / VALUE : 26°C   ( '°' = LCD 문자 코드 223 )
 *            형식 오류 → 시리얼 모니터 "[무효] 이유" + 보낸 쪽에 !ERR@코드# 회신, LCD 에 "SENSOR: ERR"
 * 장/주차  : 12~13장 시리얼·블루투스 (+6장 DHT22, 10장 LCD, 7장 PWM) / 과제 13주(1) (task/13.png)
 * 출처     : survey/TASKS.md 13.png (프레임 표, LCD 그림, BT 설정), original_code/CH13/CH13-01 (Serial3(12,13)),
 *            CH13-03 (프레임/GET 응답 구조), original_code/CH10 LCD, original_code/CH06 DHT22,
 *            02_교재_강의_기본실습/CH13_Bluetooth/_EXTRA_자체제작/CH13_X02 (프레임 파서) + LCD 표시 추가
 * 준비 부품: NodeMCU 1, HC-06 1, LED 1 + 220Ω~1KΩ 1, DHT22 1(모듈형이 아니면 DATA-3.3V 사이 10KΩ 풀업), I2C LCD 16x2 1,
 *            스마트폰(Serial Bluetooth Terminal 등 BT 시리얼 앱)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : HC-06 VCC-3.3V(또는 5V 모듈이면 VIN), GND-GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)  (교재 Serial3(12,13))
 *            LCD SCL-D1(GPIO5), SDA-D2(GPIO4), VCC-VIN(5V)/3V3, GND-GND
 *            LED D5(GPIO14) - 저항 - GND  (PWM 가능)
 *            DHT22 VCC-3.3V, GND-GND, DATA-D3(GPIO0)
 *            [DHT22 핀 선택 이유] 표준 D7 은 HC-06 RXD 쪽(TxPin) 과 충돌, D1/D2 는 LCD, D5 는 LED, D6 은 HC-06 → 남는 D3.
 *            D3(GPIO0)는 부팅 시 HIGH 여야 하는데 DHT22 DATA 는 풀업으로 평소 HIGH → 정상 부팅.
 *            부팅이 안 되거나 값이 이상하면 D4(GPIO2, 부팅 시 HIGH 필요, 온보드 LED 공유)로 옮기고 DHTPIN 만 바꿀 것
 *            (검수 수정: D0(GPIO16)은 코어가 INPUT_PULLUP을 무시해 외부 풀업이 있어도 DHT 불가)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 아무거나("새 줄" 권장) / HC-06 57600 bps (사전에 AT+BAUD7 로 변경, README 참고)
 * 입력 예시: !LED@ON#   !LEDPWM@512#   !GET@dhtTEMP#   !GET@dhtHUMI#   !LED@OFF#   (폰 앱에서도 똑같이)
 * 예상 출력:
 *   [Serial] !LED@ON# → LED ON                            LCD: SENSOR: LED     / VALUE : ON
 *   [BT] !LEDPWM@512# → PWM 512                           LCD: SENSOR: LEDPWM  / VALUE : 512
 *   [BT] !GET@dhtTEMP#  → BT 로 응답 !dhtTEMP@26.3#        LCD: SENSOR: dhtTEMP / VALUE : 26°C
 *   [Serial] !GET@dhtHUMI#  → 응답 !dhtHUMI@40.1#          LCD: SENSOR: dhtHUMI / VALUE : 40%
 *   [무효] (Serial) !LEDPWM@2000# : LEDPWM 값은 0~1023  → !ERR@LEDPWM#
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, BT 속도, 프레임 기호, 소수 자리(REPLY_DECIMALS, LCD_DECIMALS), REPLY_TO_BOTH
 *            [시험 수정 구간: 명령 처리] → 센서명 추가
 * 원본 대비: 해당 없음(자체 작성). 응답을 어디로 보낼지 슬라이드에 없음 → 요청이 온 쪽으로 회신(REPLY_TO_BOTH=true 면 양쪽).
 *            LCD 값 소수 자리: 슬라이드 그림 "26°C" 에 맞춰 LCD_DECIMALS=0, 프레임 응답은 REPLY_DECIMALS=1.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>    // 소프트웨어 시리얼 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include <DHT.h>               // DHT 센서 라이브러리 (Adafruit)

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6(GPIO12) ← HC-06 TXD
#define TxPin 13                 // D7(GPIO13) → HC-06 RXD
const long BT_BAUD = 57600;      // HC-06 속도 (과제 57600 = AT+BAUD7 / 교재 38400 / 공장값 9600)
const long SERIAL_BAUD = 115200; // 시리얼 모니터 속도
#define LED_PIN D5               // LED (PWM)
#define DHTPIN D3                // DHT22 DATA (위 핀 선택 이유 참고)
#define DHTTYPE DHT22            // 센서 종류 (DHT11 이면 DHT11)
#define lcdAddress 0x27          // LCD 주소 (안 되면 0x3F)
const int PWM_MAX = 1023;        // LEDPWM 최대값 (과제: 0~1023)
const char START_CH = '!';       // 시작문자
const char SEP_CH   = '@';       // 구분자
const char END_CH   = '#';       // 종료문자
const int REPLY_DECIMALS = 1;    // 응답 프레임 값 소수 자리 (!dhtTEMP@26.3#)
const int LCD_DECIMALS = 0;      // LCD 값 소수 자리 (슬라이드 "26°C" → 0)
const bool REPLY_TO_BOTH = false;// true: GET 응답을 시리얼·BT 양쪽에 보냄
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);                // 소프트시리얼 객체명 Serial3 (과제 지정)
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);            // 16열 2행 LCD
DHT dht(DHTPIN, DHTTYPE);                            // DHT22 객체

const int SRC_SERIAL = 0;        // 프레임이 시리얼 모니터에서 옴
const int SRC_BT = 1;            // 프레임이 BT(스마트폰)에서 옴
const unsigned int MAX_LEN = 40; // 프레임 내용 최대 길이

String serBuf = "";  bool serIn = false;   // 시리얼 모니터용 수신 버퍼/상태
String btBuf = "";   bool btIn = false;    // BT 용 수신 버퍼/상태

// 출처 이름 (출력용)
String srcName(int src) {
  return (src == SRC_BT) ? "BT" : "Serial";
}

// LCD 표시: 1행 "SENSOR: 이름", 2행 "VALUE : 값" (이름·값은 9열 = setCursor(8, 행) 부터, 최대 8칸)
void lcdShow(String name, String value) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SENSOR: ");          // 1~6열 SENSOR, 7열 ':', 8열 빈칸
  lcd.setCursor(8, 0);
  lcd.print(name.substring(0, 8));
  lcd.setCursor(0, 1);
  lcd.print("VALUE : ");          // 1~5열 VALUE, 6열 빈칸, 7열 ':', 8열 빈칸
  lcd.setCursor(8, 1);
  lcd.print(value.substring(0, 8));
}

// 온도/습도 값을 LCD 용 문자열로: 26 + '°'(223) + "C" / 40 + "%"
String lcdValue(String what, float v) {
  String s = String(v, LCD_DECIMALS);
  if (what == "dhtTEMP") { s += (char)223; s += "C"; }
  else if (what == "dhtHUMI") s += "%";
  return s;
}

// 프레임을 보낸 쪽으로 응답 송신 (+ 시리얼 모니터에 기록)
void sendTo(int src, String msg) {
  if (src == SRC_BT || REPLY_TO_BOTH) {
    Serial3.print(msg);            // 폰 앱으로 (앱에서 줄바꿈이 필요하면 println)
    Serial.println("        → BT 로 응답 " + msg);
  }
  if (src == SRC_SERIAL || REPLY_TO_BOTH) {
    Serial.println("        → 응답 " + msg);
  }
}

// 무효 프레임: 시리얼 모니터에 이유, 보낸 쪽에 !ERR@코드#, LCD 에 ERR 표시
void reportInvalid(int src, String what, String reason, String code) {
  Serial.println("[무효] (" + srcName(src) + ") " + what + " : " + reason);
  String err = String(START_CH) + "ERR" + SEP_CH + code + END_CH;
  if (src == SRC_BT) Serial3.print(err);
  else Serial.println("        → " + err);
  lcdShow("ERR", code);
}

// 문자열이 0 이상의 정수로만 되어 있는지 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// GET 요청 처리: DHT22 값을 읽어 !이름@값# 응답 + LCD 표시
void getResponse(int src, String what) {
  float v;
  if (what == "dhtTEMP") v = dht.readTemperature();   // 섭씨 온도 (readTemperature(false) 와 같음)
  else if (what == "dhtHUMI") v = dht.readHumidity(); // 상대 습도 %
  else { reportInvalid(src, "GET@" + what, "GET 대상은 dhtTEMP / dhtHUMI", "GET"); return; }

  if (isnan(v)) {                                     // 센서 읽기 실패
    Serial.println("[오류] DHT22 읽기 실패 — 배선·풀업·DHTPIN·DHTTYPE 확인 (README 점검 절차)");
    sendTo(src, String(START_CH) + what + SEP_CH + "NaN" + END_CH);
    lcdShow(what, "NaN");
    return;
  }
  sendTo(src, String(START_CH) + what + SEP_CH + String(v, REPLY_DECIMALS) + END_CH);
  lcdShow(what, lcdValue(what, v));                   // 예) SENSOR: dhtTEMP / VALUE : 26°C
}

// 공통 프레임 처리 (Serial / BT 어느 쪽에서 왔든 같은 함수)
void processFrame(String name, String value, int src) {
  Serial.print("[" + srcName(src) + "] " + String(START_CH) + name + SEP_CH + value + END_CH);
  // ===== [시험 수정 구간: 명령 처리] =====
  if (name == "LED") {
    if (value == "ON")       { digitalWrite(LED_PIN, HIGH); Serial.println(" → LED ON");  lcdShow(name, value); }
    else if (value == "OFF") { digitalWrite(LED_PIN, LOW);  Serial.println(" → LED OFF"); lcdShow(name, value); }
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
  }
  else if (name == "GET") {
    Serial.println();
    getResponse(src, value);
  }
  else if (name == "dhtTEMP" || name == "dhtHUMI") {  // 표의 응답 프레임을 받은 경우 → LCD 에 표시만
    Serial.println(" → LCD 표시");
    String shown = value;
    if (name == "dhtTEMP") { shown += (char)223; shown += "C"; }
    else shown += "%";
    lcdShow(name, shown);
  }
  else {
    Serial.println();
    reportInvalid(src, name + "@" + value, "알 수 없는 센서명", "NAME");
  }
  // ===== [명령 처리 끝] =====
}

// 완성된 프레임 내용 "이름@값" 분리
void handleBody(String body, int src) {
  int sep = body.indexOf(SEP_CH);
  String whole = String(START_CH) + body + END_CH;
  if (sep < 0)                       { reportInvalid(src, whole, "구분자 '@' 없음", "FORMAT"); return; }
  if (sep == 0)                      { reportInvalid(src, whole, "센서명 비어 있음", "FORMAT"); return; }
  if (sep == (int)body.length() - 1) { reportInvalid(src, whole, "값 비어 있음", "FORMAT"); return; }
  String name = body.substring(0, sep);
  String value = body.substring(sep + 1);
  name.trim();
  value.trim();
  processFrame(name, value, src);
}

// 문자 단위 파서: '!' 시작 → '#' 완성. 출처별 버퍼(buf)·상태(inFrame) 사용
void feedChar(char c, String &buf, bool &inFrame, int src) {
  if (c == START_CH) {                               // 새 프레임 시작
    if (inFrame && buf.length() > 0) reportInvalid(src, String(START_CH) + buf, "종료문자 '#' 없이 새 프레임", "FORMAT");
    inFrame = true;
    buf = "";
  }
  else if (c == '\r' || c == '\n') {                 // 줄 끝: 미완성 프레임 버림
    if (inFrame && buf.length() > 0) reportInvalid(src, String(START_CH) + buf, "종료문자 '#' 없음", "FORMAT");
    inFrame = false;
    buf = "";
  }
  else if (!inFrame) {                               // 프레임 밖 문자는 무시
  }
  else if (c == END_CH) {                            // 프레임 완성
    inFrame = false;
    handleBody(buf, src);
    buf = "";
  }
  else {
    buf += c;                                        // 내용 누적
    if (buf.length() > MAX_LEN) {
      reportInvalid(src, String(START_CH) + buf.substring(0, 10) + "...", "프레임이 너무 김", "LENGTH");
      inFrame = false;
      buf = "";
    }
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);   // 시리얼 모니터
  Serial3.begin(BT_BAUD);      // HC-06 (57600)
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  analogWriteRange(PWM_MAX);   // PWM 0~1023 (코어 3.x 기본 255 이므로 반드시 지정)
  dht.begin();
  lcd.init();                  // lcd 초기화
  lcd.backlight();             // 백라이트 켜기
  lcdShow("READY", "BT " + String(BT_BAUD));
  Serial.println();
  Serial.println("BT+시리얼 프레임 제어 준비 (BT " + String(BT_BAUD) + " bps)");
  Serial.println("!LED@ON#  !LED@OFF#  !LEDPWM@512#  !GET@dhtTEMP#  !GET@dhtHUMI#");
}

void loop() {
  while (Serial.available()) {                 // 시리얼 모니터 입력
    feedChar((char)Serial.read(), serBuf, serIn, SRC_SERIAL);
  }
  while (Serial3.available()) {                // 스마트폰 BT 입력
    feedChar((char)Serial3.read(), btBuf, btIn, SRC_BT);
  }
}
