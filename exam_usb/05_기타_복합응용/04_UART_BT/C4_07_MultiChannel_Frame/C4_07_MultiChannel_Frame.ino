/*
 * ==================================================================
 * 코드명   : C4_07_MultiChannel_Frame
 * 분류     : [자체] 12·13장 종합 — 같은 명령 프레임을 3개 채널(시리얼 / 블루투스 / 보드간 UART)에서 처리
 * 구현 기능: 시리얼 모니터(Serial), HC-06 블루투스(Serial3), 다른 NodeMCU 와의 UART 링크(SerialL) 세 곳에서
 *            들어온 "@명령#값!" 프레임을 하나의 processFrame() 이 처리하고, 응답은 "명령이 들어온 채널"로만 돌려보냄.
 *              @LED#1! / @LED#0!  → LED(D5) ON/OFF         @PWM#0~1023! → LED 밝기
 *              @GET#LED!          → "@LED#값!"              @GET#SRC!    → 이 명령이 온 채널 이름 "@SRC#BT!"
 *              @GET#CNT!          → 채널별 처리 횟수 "@CNT#S2,B1,U3!"
 *              @ECHO#문자열!      → 같은 채널로 "@ECHO#문자열!" 되돌림
 *              그 외 → "@ERR#CMD!" / 형식 오류 → "@ERR#FORMAT!"
 *            모든 채널의 수신 내용은 시리얼 모니터에 "[BT] @LED#1!" 처럼 기록(로그).
 * 장/주차  : 12장 시리얼 + 13장 블루투스 / 12주
 * 출처     : 자체 제작 (프레임/FrameAnalysis 구조: original_code/CH13/CH13-03_BT_SensorCtrl_Frame_book.txt,
 *            CH12/CH12-05_SerialFrame_LED_RGB_book.txt, SoftwareSerial Serial3(12,13): CH13-01 snippet)
 * 준비 부품: NodeMCU 1 (+ 링크 상대 NodeMCU 1), HC-06 1, LED 1 + 220Ω, 스마트폰
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : [채널1] 시리얼 모니터 = USB (GPIO1/GPIO3, 하드웨어 UART0)
 *            [채널2] HC-06  TXD → D6(GPIO12), RXD ← D7(GPIO13), VCC-3V, GND           (Serial3, 교재 표준)
 *            [채널3] 상대 NodeMCU TX → D1(GPIO5),  상대 RX ← D2(GPIO4),  GND 공통       (SerialL)
 *                    상대 보드는 C4_01_UARTChat_A 를 그대로 써도 됨: 그 보드의 D7→이 보드 D1, D6←이 보드 D2,
 *                    그 보드 시리얼 모니터에 @LED#1! 을 치면 이 보드가 처리하고 "@OK#LED!" 가 그 창에 표시됨.
 *            LED D5(GPIO14)-220Ω-GND
 *            ★ 핀 예산: UART0(USB) + D6/D7(BT) + D1/D2(링크) + D5(LED) → 남는 핀 D0, D3, D4(온보드 LED), D8, A0.
 *              I2C LCD 와 함께 써야 하면 링크를 D3(RX)/D4(TX) 로 옮길 것(둘 다 평소 HIGH 라 부팅에 문제 없음).
 *            ★ SoftwareSerial 주의: 아두이노 우노(AVR) 는 SoftwareSerial 이 "한 번에 하나만 수신(listen)" 이라
 *              listen() 으로 번갈아 바꿔야 하고, 듣지 않는 포트로 온 데이터는 버려진다.
 *              ESP8266 코어 3.1.2 의 SoftwareSerial(EspSoftwareSerial)은 핀마다 인터럽트로 수신하므로
 *              listen() 은 "이 포트 수신 켜기"일 뿐 다른 포트를 끄지 않음 → 두 포트가 동시에 수신 가능(코드 확인).
 *              다만 소프트웨어 방식이라 양쪽에서 동시에 많이 들어오면 비트 타이밍이 흔들릴 수 있으므로
 *              두 링크 모두 9600 이하, 프레임은 짧게 사용. 우노식 번갈아 듣기를 보려면 USE_LISTEN_SWITCH=true.
 * 시리얼   : 시리얼 모니터 115200 bps(줄 끝 아무거나) / HC-06 BT_BAUD / 링크 LINK_BAUD
 * 입력 예시: (시리얼) @GET#SRC!   (폰) @LED#1!   (상대 보드) @PWM#200!   (아무 채널) @GET#CNT!
 * 예상 출력: 시리얼 창 "[시리얼] @GET#SRC!  → @SRC#SERIAL!"  (응답은 시리얼로)
 *            폰 앱 "@OK#LED!"                (시리얼 창에는 "[BT] @LED#1!  → @OK#LED!" 로그만)
 *            상대 보드 창 "@OK#PWM!"
 *            @GET#CNT! → "@CNT#S1,B1,U1!"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 속도, 프레임 문자 / [시험 수정 구간: 명령 처리] → 명령 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define BT_RX   12                    // D6 ← HC-06 TXD
#define BT_TX   13                    // D7 → HC-06 RXD
#define LINK_RX 5                     // D1 ← 상대 보드 TX   (LCD 사용 시 0 = D3)
#define LINK_TX 4                     // D2 → 상대 보드 RX   (LCD 사용 시 2 = D4)
const long BT_BAUD = 9600;            // HC-06 속도 (9600 / 38400 / 57600)
const long LINK_BAUD = 9600;          // 보드간 링크 속도 (상대와 같게)
const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
const bool REPLY_NEWLINE = true;      // 응답 끝에 '\n' 붙이기 (상대가 줄 단위로 읽는 스케치면 true)
const int ledPin = 14;                // D5 LED
const bool USE_LISTEN_SWITCH = false; // true: 우노처럼 BT/링크를 LISTEN_SLICE 마다 번갈아 수신 (데이터 손실 시연용)
const unsigned long LISTEN_SLICE = 2000;
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(BT_RX, BT_TX);     // 채널2: 블루투스
SoftwareSerial SerialL(LINK_RX, LINK_TX); // 채널3: 보드간 UART 링크

const int SRC_SERIAL = 0;
const int SRC_BT = 1;
const int SRC_LINK = 2;
String bufS = "", bufB = "", bufL = ""; // 채널별 프레임 버퍼 (섞이지 않게 따로)
int cntS = 0, cntB = 0, cntL = 0;       // 채널별 처리 횟수
int ledPwm = 0;
boolean listenBT = true;                // USE_LISTEN_SWITCH 용
unsigned long lastSwitch = 0;

// 채널 번호 → 이름
String srcName(int src) {
  if (src == SRC_BT) return "BT";
  if (src == SRC_LINK) return "LINK";
  return "SERIAL";
}

// 응답 프레임
String makeFrame(String name, String value) {
  return String(FRAME_START) + name + String(FRAME_SEP) + value + String(FRAME_END);
}

// 응답을 명령이 온 채널로 전송
void reply(int src, String msg) {
  String out = msg + (REPLY_NEWLINE ? "\n" : "");
  if (src == SRC_BT) Serial3.print(out);
  else if (src == SRC_LINK) SerialL.print(out);
  else Serial.print(out);
  if (src != SRC_SERIAL) Serial.println("   → (" + srcName(src) + " 로 응답) " + msg); // 로그
}

// 0 이상 정수 검사
bool isUInt(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) if (!isDigit(s.charAt(i))) return false;
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// 프레임 분석 (모든 채널 공통)
void FrameAnalysis(String sensorName, String sensorValue, int src) {
  sensorName.toUpperCase();
  if (sensorName == "LED") {
    if (sensorValue == "1") ledPwm = 1023;
    else if (sensorValue == "0") ledPwm = 0;
    else { reply(src, makeFrame("ERR", "RANGE")); return; }
    analogWrite(ledPin, ledPwm);
    reply(src, makeFrame("OK", "LED"));
  }
  else if (sensorName == "PWM") {
    if (!isUInt(sensorValue) || sensorValue.toInt() > 1023) { reply(src, makeFrame("ERR", "RANGE")); return; }
    ledPwm = sensorValue.toInt();
    analogWrite(ledPin, ledPwm);
    reply(src, makeFrame("OK", "PWM"));
  }
  else if (sensorName == "GET") {
    String v = sensorValue; v.toUpperCase();
    if (v == "LED") reply(src, makeFrame("LED", String(ledPwm)));
    else if (v == "SRC") reply(src, makeFrame("SRC", srcName(src)));
    else if (v == "CNT") reply(src, makeFrame("CNT", "S" + String(cntS) + ",B" + String(cntB) + ",U" + String(cntL)));
    else reply(src, makeFrame("ERR", "GET"));
  }
  else if (sensorName == "ECHO") {
    reply(src, makeFrame("ECHO", sensorValue));
  }
  else {
    reply(src, makeFrame("ERR", "CMD"));
  }
}
// ===== [명령 처리 끝] =====

// 공통 프레임 처리: 어느 채널에서 왔든 여기로 모임
void processFrame(String frameStr, int src) {
  frameStr.trim();
  if (src == SRC_SERIAL) cntS++;
  else if (src == SRC_BT) cntB++;
  else cntL++;
  Serial.println("[" + srcName(src) + "] " + String(FRAME_START) + frameStr + String(FRAME_END));
  int sep = frameStr.indexOf(FRAME_SEP);
  if (sep < 0) { reply(src, makeFrame("ERR", "FORMAT")); return; }
  String sensorName = frameStr.substring(0, sep);
  String sensorValue = frameStr.substring(sep + 1);
  sensorName.trim(); sensorValue.trim();
  FrameAnalysis(sensorName, sensorValue, src);
}

// 문자 단위 프레임 조립 (채널별 버퍼 사용)
void feedChar(char ch, String &buf, int src) {
  if (ch == FRAME_START) { buf = String(FRAME_START); return; }
  if (buf.length() == 0) return;          // 시작문자 전(줄바꿈 등) 무시
  if (ch == FRAME_END) { processFrame(buf.substring(1), src); buf = ""; return; }
  buf += ch;
  if (buf.length() > 60) buf = "";
}

// 1회 실행
void setup() {
  pinMode(ledPin, OUTPUT);
  analogWriteRange(1023);
  analogWrite(ledPin, 0);
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);     // begin() 이 수신도 켬
  SerialL.begin(LINK_BAUD);
  if (USE_LISTEN_SWITCH) SerialL.stopListening(); // 번갈아 듣기 모드: BT 부터
  Serial.println();
  Serial.println("3채널 공통 프레임 처리 준비: 시리얼 / BT(D6,D7) / 링크(D1,D2)");
  Serial.println("예: @LED#1!  @PWM#300!  @GET#LED!  @GET#SRC!  @GET#CNT!  @ECHO#hi!");
}

// 반복: 세 채널을 차례로 확인
void loop() {
  if (USE_LISTEN_SWITCH && millis() - lastSwitch >= LISTEN_SLICE) {  // 우노 방식 시연
    lastSwitch = millis();
    listenBT = !listenBT;
    if (listenBT) { SerialL.stopListening(); Serial3.listen(); }
    else          { Serial3.stopListening(); SerialL.listen(); }
    Serial.println("(listen → " + String(listenBT ? "BT" : "LINK") + ")");
  }

  while (Serial.available())  feedChar((char)Serial.read(),  bufS, SRC_SERIAL);
  while (Serial3.available()) feedChar((char)Serial3.read(), bufB, SRC_BT);
  while (SerialL.available()) feedChar((char)SerialL.read(), bufL, SRC_LINK);
}
