/*
 * ==================================================================
 * 코드명   : C4_05_BT_DHT22_ReqReply
 * 분류     : [자체] 13장 HC-06 블루투스 + 6장 DHT22 (요청 → 응답 / 주기 자동 전송)
 * 구현 기능: 스마트폰 BT 앱(또는 시리얼 모니터)에서 요청 프레임 →
 *              @GET#TMP! → "@TMP#24.5!"        @GET#HUM! → "@HUM#40.1!"
 *              @GET#ALL! → "@ALL#24.5,40.1!"   @PER#5!   → 5초마다 @ALL#..! 자동 전송 (@PER#0! = 끔)
 *              센서 실패 → "@ERR#SENSOR!"      모르는 요청 → "@ERR#CMD!"
 *            응답은 요청이 온 채널(BT/시리얼)로, 자동 전송은 BT 와 시리얼 모두로 보냄.
 *            (교재 실험 13-3 의 @GET#TMP! → @TMP#30! 응답 구조를 DHT22 로 바꾼 형태)
 * 장/주차  : 13장 블루투스 + 6장 센서 / 12주
 * 출처     : 자체 제작 (GET 프레임 구조: original_code/CH13/CH13-03_BT_SensorCtrl_Frame_book.txt,
 *            DHT: original_code/CH15/CH15-02 교재판)
 * 준비 부품: NodeMCU 1, HC-06 1, DHT22 1, 스마트폰(BT 시리얼 터미널 앱)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : HC-06 VCC-3V(또는 VU), GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)
 *            DHT22 DATA-D5(GPIO14), VCC-3V, GND   ★ 교재 표준 DHT D7 은 HC-06 RXD(=ESP TX D7) 와 충돌 → D5 로 이동
 * 시리얼   : 시리얼 모니터 115200 bps / HC-06 BT_BAUD (9600 공장 기본 / 38400 교재 / 57600 과제13)
 * 입력 예시: @GET#TMP!   @GET#HUM!   @GET#ALL!   @PER#5!   @PER#0!   @GET#XYZ!
 * 예상 출력: 앱 "@TMP#24.5!"  /  "@HUM#40.1!"  /  "@ALL#24.5,40.1!"  / (5초마다) "@ALL#24.6,40.0!"
 *            시리얼 "[BT] @GET#TMP!  → @TMP#24.5!"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → BT 속도, 프레임 문자, DHT 핀, 소수 자릿수
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6 ← HC-06 TXD
#define TxPin 13                 // D7 → HC-06 RXD
const long BT_BAUD = 9600;       // 9600 / 38400 / 57600
const char FRAME_START = '@';    // 과제13 형식이면 '!'
const char FRAME_SEP   = '#';    // 과제13 형식이면 '@'
const char FRAME_END   = '!';    // 과제13 형식이면 '#'
const int DHTPin = 14;           // D5(GPIO14)
#define DHTType DHT22
const int DECIMALS = 1;          // 응답 소수 자릿수 (교재처럼 정수로 하려면 0)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);
DHT dht(DHTPin, DHTType);

const int SRC_SERIAL = 0;
const int SRC_BT = 1;
const int SRC_ALL = 2;           // 자동 전송: 두 채널 모두
String btBuf = "", serBuf = "";
unsigned long period = 0;        // 자동 전송 주기(ms), 0 = 끔
unsigned long lastPush = 0;

// 응답 프레임 "@이름#값!"
String makeFrame(String name, String value) {
  return String(FRAME_START) + name + String(FRAME_SEP) + value + String(FRAME_END);
}

// 응답 전송 (src 채널로)
void reply(int src, String msg) {
  if (src == SRC_BT || src == SRC_ALL) Serial3.print(msg);
  Serial.println("   → " + msg);   // 시리얼 모니터에는 항상 기록
}

// 온습도 프레임 만들기: what = "TMP" / "HUM" / "ALL"
String sensorFrame(String what) {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) return makeFrame("ERR", "SENSOR");
  if (what == "TMP") return makeFrame("TMP", String(t, DECIMALS));
  if (what == "HUM") return makeFrame("HUM", String(h, DECIMALS));
  return makeFrame("ALL", String(t, DECIMALS) + "," + String(h, DECIMALS));
}

// ===== [시험 수정 구간: 명령 처리] =====
// 프레임 분석
void FrameAnalysis(String sensorName, String sensorValue, int src) {
  sensorName.toUpperCase();
  sensorValue.toUpperCase();
  if (sensorName == "GET") {
    if (sensorValue == "TMP" || sensorValue == "HUM" || sensorValue == "ALL") reply(src, sensorFrame(sensorValue));
    else reply(src, makeFrame("ERR", "CMD"));
  }
  else if (sensorName == "PER") {
    long sec = sensorValue.toInt();
    if (sec < 0 || sec > 3600) { reply(src, makeFrame("ERR", "RANGE")); return; }
    period = (unsigned long)sec * 1000UL;
    lastPush = millis();
    reply(src, makeFrame("PER", String(sec)));
  }
  else {
    reply(src, makeFrame("ERR", "CMD"));
  }
}
// ===== [명령 처리 끝] =====

// 프레임 내용("이름#값") 처리
void processFrame(String frameStr, int src) {
  frameStr.trim();
  Serial.println("[" + String(src == SRC_BT ? "BT" : "시리얼") + "] " + String(FRAME_START) + frameStr + String(FRAME_END));
  int sep = frameStr.indexOf(FRAME_SEP);
  if (sep < 0) { reply(src, makeFrame("ERR", "FORMAT")); return; }
  String sensorName = frameStr.substring(0, sep);
  String sensorValue = frameStr.substring(sep + 1);
  sensorName.trim(); sensorValue.trim();
  FrameAnalysis(sensorName, sensorValue, src);
}

// 문자 단위 프레임 조립 (시작~종료 문자)
void feedChar(char ch, String &buf, int src) {
  if (ch == FRAME_START) { buf = String(FRAME_START); return; }
  if (buf.length() == 0) return;
  if (ch == FRAME_END) { processFrame(buf.substring(1), src); buf = ""; return; }
  buf += ch;
  if (buf.length() > 60) buf = "";
}

// 1회 실행
void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  dht.begin();
  Serial.println();
  Serial.println("BT DHT22 요청/응답 준비 (HC-06 " + String(BT_BAUD) + " bps)");
  Serial.println("요청: @GET#TMP!  @GET#HUM!  @GET#ALL!  @PER#5!(자동)  @PER#0!(끔)");
}

// 반복: 두 채널 수신 + 자동 전송
void loop() {
  while (Serial3.available()) feedChar((char)Serial3.read(), btBuf, SRC_BT);
  while (Serial.available()) feedChar((char)Serial.read(), serBuf, SRC_SERIAL);

  if (period > 0 && millis() - lastPush >= period) {
    lastPush = millis();
    Serial.println("[자동 전송]");
    reply(SRC_ALL, sensorFrame("ALL"));
  }
}
