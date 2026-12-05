/*
 * ==================================================================
 * 코드명   : L08_06_FullSystem_B_EndNode
 * 분류     : [자체] 보충/응용 (실험 14-3 양방향 + 8-4 터치 인터럽트 + 7장 PWM RGB + DHT22 종합)
 * 구현 기능: 게이트웨이(116) 명령 처리 엔드노드
 *            @GET#DHT! → @DHT#T,H!  /  @LED#1!·@LED#0! → @ACK#LED=1!
 *            @RGB#r,g,b! → @ACK#RGB=r,g,b!  /  @STATUS#0! → @STATUS#T=..,H=..,LED=..,RGB=r/g/b,TCH=n!
 *            모르는 명령 → @ERR#CMD!   +  D4 터치(하드웨어 인터럽트 FALLING) 시 @TOUCH#n! 를 먼저 보냄(push)
 *            상태가 바뀔 때마다 시리얼 모니터에 상태 출력
 * 장/주차  : 14장 LoRa + 8장 인터럽트 + 7장 PWM + 15장 DHT22 / 13주 종합
 * 출처     : original_code/CH14/CH14-05_TxBiDirection_book.txt (sendData, DHT22 D7),
 *            original_code/CH08/CH08-06_TouchRGB_book.txt (터치 D4 FALLING, IRAM_ATTR, RGB D1/D2/D3)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, RGB LED(캐소드 공통) 1 + 220Ω×3, LED 1 + 220Ω, 터치스위치 1
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 *            LED(+)-220Ω-D0(GPIO16), LED(-)-GND   (D0은 PWM/인터럽트 불가 → ON/OFF만)
 *            터치 S-D4(GPIO2), V-3V3, GND-GND (터치 시 LOW → FALLING. 온보드 LED도 같이 켜짐 = 정상)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (이 보드는 상태 출력만)
 * 입력 예시: (A 보드에서) DHT / LED ON / RGB RED / STATUS, (B 보드) D4 터치
 * 예상 출력:
 *   [B 모니터]                                  [A 모니터]
 *   [수신] @GET#DHT! (RSSI -40)                  > DHT
 *   [송신] @DHT#24.50,40.10!                      [송신] @GET#DHT!
 *   상태: T=24.50 H=40.10 LED=0 RGB=0/0/0 TCH=0   [수신] @DHT#24.50,40.10! → 온도 24.50 습도 40.10
 *   [수신] @RGB#255,0,0!                          > RGB RED
 *   [송신] @ACK#RGB=255,0,0!                      [수신] @ACK#RGB=255,0,0!
 *   [터치] 1회
 *   [송신] @TOUCH#1!                              [수신] @TOUCH#1! → B 터치 1회
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, 프레임 문자
 * 원본 대비: 신규 작성. receiveFrame/processFrame/sendFrame 함수 이름은 자체 제작(교재 아님).
 *            analogWriteRange(255) 명시 → RGB 값 0~255.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const int rLedPin = D1;      // RGB 빨강 (GPIO5)
const int gLedPin = D2;      // RGB 초록 (GPIO4)
const int bLedPin = D3;      // RGB 파랑 (GPIO0)
const int ledPin  = D0;      // 일반 LED (GPIO16, ON/OFF만)
const int touchSensorPin = D4;  // 터치스위치 (GPIO2)
const int DHTPin = 13;       // D7(GPIO13) DHT22 DATA
#define DHTType DHT22
const unsigned long DEBOUNCE_MS = 300;   // 터치 중복 인터럽트 무시 시간

const char FRAME_START = '@';            // 프레임 시작 문자
const char FRAME_SEP   = '#';            // 명령/값 구분 문자
const char FRAME_END   = '!';            // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include "DHT.h"
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 수신한 프레임을 보낸 주소
int rxRSSI = 0;              // 수신 신호 세기
int rxSNR = 0;               // 수신 SNR

DHT dht(DHTPin, DHTType);    // DHT 객체 생성
String frameCmd = "";        // parseFrame 결과: 명령
String frameVal = "";        // parseFrame 결과: 값

// 현재 상태
float lastTemp = NAN, lastHumi = NAN;    // 마지막 측정값
int ledState = 0;                        // LED 0/1
int rVal = 0, gVal = 0, bVal = 0;        // RGB 값 0~255

// ISR과 loop가 같이 쓰는 변수 → volatile
volatile int touchCount = 0;             // 터치 횟수
volatile boolean touchFlag = false;      // 터치 발생 표시
volatile unsigned long lastTouchTime = 0;

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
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
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기: makeFrame("DHT", "24.5,40.1") → "@DHT#24.5,40.1!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}

// [자체] 프레임 해석: "@LED#1!" → frameCmd="LED", frameVal="1". 형식이 아니면 false
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// ---------- 아래 receiveFrame / processFrame / sendFrame 은 자체 제작 이름 (교재 아님) ----------

// [자체] 프레임 송신: sendFrame("ACK", "LED=1") → "@ACK#LED=1!" 를 게이트웨이로
void sendFrame(String cmd, String val) {
  loraSend(PEER_ADDRESS, makeFrame(cmd, val));
}

// [자체] 프레임 수신: LoRa에 프레임이 오면 processFrame 호출
void receiveFrame() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (parseFrame(rx)) processFrame(frameCmd, frameVal);
  else sendFrame("ERR", "FRAME");          // @...#...! 형식이 아님
}

// 터치 하드웨어 인터럽트 서비스 루틴 (ISR 안에서 Serial/LoRa/delay 금지 → 플래그만)
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastTouchTime < DEBOUNCE_MS) return;
  lastTouchTime = now;
  touchCount++;
  touchFlag = true;
}

// RGB LED 출력 (PWM 0~255)
void RGBLED_Set(int r, int g, int b) {
  rVal = constrain(r, 0, 255);
  gVal = constrain(g, 0, 255);
  bVal = constrain(b, 0, 255);
  analogWrite(rLedPin, rVal);
  analogWrite(gLedPin, gVal);
  analogWrite(bLedPin, bVal);
}

// DHT22 읽기 → 성공 true
bool readDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 읽기 실패 !");
    return false;
  }
  lastTemp = t;
  lastHumi = h;
  return true;
}

// 현재 상태를 시리얼 모니터에 출력
void printStatus() {
  Serial.println("상태: T=" + String(lastTemp) + " H=" + String(lastHumi) + " LED=" + String(ledState) +
                 " RGB=" + String(rVal) + "/" + String(gVal) + "/" + String(bVal) + " TCH=" + String(touchCount));
}

// ===== [시험 수정 구간: 명령 처리] =====
// [자체] 명령 처리: cmd/val 에 따라 장치 제어 후 응답
void processFrame(String cmd, String val) {
  if (cmd == "GET" && val == "DHT") {
    if (readDHT()) sendFrame("DHT", String(lastTemp) + "," + String(lastHumi));
    else sendFrame("ERR", "DHT");
  }
  else if (cmd == "LED") {
    ledState = (val == "1" || val == "ON") ? 1 : 0;
    digitalWrite(ledPin, ledState ? HIGH : LOW);
    sendFrame("ACK", "LED=" + String(ledState));
  }
  else if (cmd == "RGB") {                 // 값 "r,g,b"
    int c1 = val.indexOf(',');
    int c2 = val.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) { sendFrame("ERR", "RGB"); return; }
    RGBLED_Set(val.substring(0, c1).toInt(), val.substring(c1 + 1, c2).toInt(), val.substring(c2 + 1).toInt());
    sendFrame("ACK", "RGB=" + String(rVal) + "," + String(gVal) + "," + String(bVal));
  }
  else if (cmd == "STATUS") {
    readDHT();                             // 실패하면 이전 값(nan) 그대로
    sendFrame("STATUS", "T=" + String(lastTemp) + ",H=" + String(lastHumi) + ",LED=" + String(ledState) +
              ",RGB=" + String(rVal) + "/" + String(gVal) + "/" + String(bVal) + ",TCH=" + String(touchCount));
  }
  else {
    sendFrame("ERR", "CMD");               // 모르는 명령
  }
  printStatus();
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  loraSetup();

  analogWriteRange(255);                   // 코어 3.x 기본 255지만 명시 (RGB 값 0~255)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  RGBLED_Set(0, 0, 0);
  digitalWrite(ledPin, LOW);

  pinMode(DHTPin, INPUT);
  dht.begin();

  pinMode(touchSensorPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);  // 터치 순간(HIGH→LOW)
  Serial.println("엔드노드 준비 완료 (명령 대기, D4 터치 시 @TOUCH# 전송)");
  printStatus();
}

void loop() {
  receiveFrame();                          // 1) 게이트웨이 명령 처리

  if (touchFlag) {                         // 2) 터치 이벤트 push (ISR 밖에서 송신)
    touchFlag = false;
    int n = touchCount;
    Serial.println("[터치] " + String(n) + "회");
    sendFrame("TOUCH", String(n));
    printStatus();
  }
}
