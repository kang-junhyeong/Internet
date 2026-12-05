/*
 * ==================================================================
 * 코드명   : C4_04_BT_LED_PWM
 * 분류     : [자체] 13장 HC-06 블루투스 프레임 제어 응용 (LED ON/OFF + PWM 밝기 + RGB)
 * 구현 기능: 스마트폰 BT 터미널 앱(또는 시리얼 모니터)에서 프레임 "@명령#값!" 전송 →
 *              @LED#1! / @LED#0!   → LED(D5) 최대 밝기 ON / OFF
 *              @PWM#0~1023!        → LED 밝기 PWM (analogWriteRange 1023)
 *              @PCT#0~100!         → LED 밝기 % 로 지정
 *              @RGB#255000128!     → RGB LED 색 (R,G,B 각 3자리 0~255)
 *              @GET#LED!           → 현재 밝기 응답 "@LED#512!"
 *            처리 결과를 "@OK#PWM!" / "@ERR#RANGE!" / "@ERR#CMD!" 로 "명령이 온 채널"(BT 또는 시리얼)에 회신.
 *            프레임 문자(시작/구분/종료)는 수정 구간에서 바꿀 수 있음: 과제 13주 형식 "!CMD@VAL#" 이면 '!','@','#'.
 *            줄바꿈 없이 와도(앱 기본) 종료문자만으로 프레임을 끊기 때문에 동작함.
 * 장/주차  : 13장 블루투스 + 7장 PWM / 12주
 * 출처     : 자체 제작 (프레임 구조·FrameAnalysis(): original_code/CH13/CH13-03_BT_SensorCtrl_Frame_book.txt,
 *            SoftwareSerial Serial3(12,13): CH13-01 snippet)
 * 준비 부품: NodeMCU 1, HC-06 1, LED 1 + 220Ω, (선택) 캐소드 공통 RGB LED + 220Ω 3, 스마트폰(BT 시리얼 터미널 앱)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3V(또는 VU 5V), GND-GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)   (Serial3)
 *            LED D5(GPIO14)-220Ω-GND / RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0), 공통-GND
 * 시리얼   : 시리얼 모니터 115200 bps(줄 끝 아무거나) / HC-06 BT_BAUD (공장 기본 9600, 교재 13-1 설정 후 38400, 과제13 57600)
 * 입력 예시: @LED#1!   @PWM#300!   @PCT#50!   @RGB#000255000!   @GET#LED!   @PWM#2000!   @ABC#1!
 * 예상 출력: 시리얼 "[BT] @PWM#300!  → LED PWM=300" , 앱 "@OK#PWM!"
 *            @GET#LED! → 앱 "@LED#300!"   /  @PWM#2000! → "@ERR#RANGE!"  /  @ABC#1! → "@ERR#CMD!"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → BT 속도, 프레임 문자, 핀 / [시험 수정 구간: 명령 처리] → 명령 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> // 소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6(GPIO12) ← HC-06 TXD
#define TxPin 13                 // D7(GPIO13) → HC-06 RXD
const long BT_BAUD = 9600;       // HC-06 속도: 9600(공장 기본) / 38400(교재) / 57600(과제13)
const char FRAME_START = '@';    // 시작 문자   (과제13 형식: '!')
const char FRAME_SEP   = '#';    // 구분 문자   (과제13 형식: '@')
const char FRAME_END   = '!';    // 종료 문자   (과제13 형식: '#')
const int ledPin  = 14;          // D5 PWM LED
const int rLedPin = 5;           // D1 RGB 빨강
const int gLedPin = 4;           // D2 RGB 초록
const int bLedPin = 0;           // D3 RGB 파랑
const int PWM_MAX = 1023;        // analogWriteRange 값
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // BT 모듈용 SoftwareSerial

const int SRC_SERIAL = 0;  // 명령이 온 채널: 시리얼 모니터
const int SRC_BT = 1;      // 명령이 온 채널: 블루투스
String btBuf = "";         // BT 프레임 버퍼
String serBuf = "";        // 시리얼 프레임 버퍼
int ledPwm = 0;            // 현재 LED 밝기

// 응답을 명령이 온 채널로 전송
void reply(int src, String msg) {
  if (src == SRC_BT) Serial3.print(msg);
  else Serial.println(msg);
  Serial.println("   응답 → " + String(src == SRC_BT ? "BT" : "시리얼") + " : " + msg);
}

// 응답 프레임 만들기 "@명령#값!"
String makeFrame(String name, String value) {
  return String(FRAME_START) + name + String(FRAME_SEP) + value + String(FRAME_END);
}

// 문자열이 0 이상 정수인지 검사
bool isUInt(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) if (!isDigit(s.charAt(i))) return false;
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// 프레임 분석: sensorName / sensorValue 로 분기 (교재 FrameAnalysis 구조)
void FrameAnalysis(String sensorName, String sensorValue, int src) {
  sensorName.toUpperCase();
  if (sensorName == "LED") {
    if (sensorValue == "1") { ledPwm = PWM_MAX; }
    else if (sensorValue == "0") { ledPwm = 0; }
    else { reply(src, makeFrame("ERR", "RANGE")); return; }
    analogWrite(ledPin, ledPwm);
    Serial.println(" LED " + String(ledPwm ? "ON" : "OFF"));
    reply(src, makeFrame("OK", "LED"));
  }
  else if (sensorName == "PWM") {
    if (!isUInt(sensorValue) || sensorValue.toInt() > PWM_MAX) { reply(src, makeFrame("ERR", "RANGE")); return; }
    ledPwm = sensorValue.toInt();
    analogWrite(ledPin, ledPwm);
    Serial.println(" LED PWM=" + String(ledPwm));
    reply(src, makeFrame("OK", "PWM"));
  }
  else if (sensorName == "PCT") {
    if (!isUInt(sensorValue) || sensorValue.toInt() > 100) { reply(src, makeFrame("ERR", "RANGE")); return; }
    ledPwm = map(sensorValue.toInt(), 0, 100, 0, PWM_MAX);
    analogWrite(ledPin, ledPwm);
    Serial.println(" LED " + sensorValue + "% (PWM=" + String(ledPwm) + ")");
    reply(src, makeFrame("OK", "PCT"));
  }
  else if (sensorName == "RGB") {
    if (sensorValue.length() != 9 || !isUInt(sensorValue)) { reply(src, makeFrame("ERR", "FORMAT")); return; }
    int redValue   = sensorValue.substring(0, 3).toInt();
    int greenValue = sensorValue.substring(3, 6).toInt();
    int blueValue  = sensorValue.substring(6).toInt();
    if (redValue > 255 || greenValue > 255 || blueValue > 255) { reply(src, makeFrame("ERR", "RANGE")); return; }
    analogWrite(rLedPin, map(redValue, 0, 255, 0, PWM_MAX));   // 0~255 → 0~1023
    analogWrite(gLedPin, map(greenValue, 0, 255, 0, PWM_MAX));
    analogWrite(bLedPin, map(blueValue, 0, 255, 0, PWM_MAX));
    Serial.println(" RGB " + String(redValue) + "," + String(greenValue) + "," + String(blueValue));
    reply(src, makeFrame("OK", "RGB"));
  }
  else if (sensorName == "GET") {
    sensorValue.toUpperCase();
    if (sensorValue == "LED") reply(src, makeFrame("LED", String(ledPwm)));
    else reply(src, makeFrame("ERR", "GET"));
  }
  else {
    reply(src, makeFrame("ERR", "CMD"));
  }
}
// ===== [명령 처리 끝] =====

// 완성된 프레임 문자열("명령#값", 시작/종료 문자 제외) 처리
void processFrame(String frameStr, int src) {
  frameStr.trim();
  Serial.println("[" + String(src == SRC_BT ? "BT" : "시리얼") + "] " + String(FRAME_START) + frameStr + String(FRAME_END));
  int sep = frameStr.indexOf(FRAME_SEP);
  if (sep < 0) { reply(src, makeFrame("ERR", "FORMAT")); return; }
  String sensorName = frameStr.substring(0, sep);        // 센서명(명령)
  String sensorValue = frameStr.substring(sep + 1);      // 제어값
  sensorName.trim(); sensorValue.trim();
  FrameAnalysis(sensorName, sensorValue, src);
}

// 문자 1개를 버퍼에 넣고, 종료문자면 프레임 처리 (시작문자 전 잡음은 버림)
void feedChar(char ch, String &buf, int src) {
  if (ch == FRAME_START) { buf = String(FRAME_START); return; }  // 새 프레임 시작
  if (buf.length() == 0) return;                                 // 시작 전 문자 무시(줄바꿈 등)
  if (ch == FRAME_END) {
    processFrame(buf.substring(1), src);                         // 시작문자 떼고 처리
    buf = "";
    return;
  }
  buf += ch;
  if (buf.length() > 60) buf = "";                               // 비정상적으로 길면 버림
}

// 1회 실행
void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWriteRange(PWM_MAX);    // 코어 3.x 기본 255 → 1023 으로 명시
  analogWrite(ledPin, 0);
  analogWrite(rLedPin, 0);
  analogWrite(gLedPin, 0);
  analogWrite(bLedPin, 0);

  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  Serial.println();
  Serial.println("BT LED/PWM 제어 준비 (HC-06 " + String(BT_BAUD) + " bps)");
  Serial.println("프레임 예: @LED#1!  @PWM#300!  @PCT#50!  @RGB#255000000!  @GET#LED!");
}

// 반복: BT·시리얼 두 채널에서 문자 수신
void loop() {
  while (Serial3.available()) feedChar((char)Serial3.read(), btBuf, SRC_BT);
  while (Serial.available()) feedChar((char)Serial.read(), serBuf, SRC_SERIAL);
}
