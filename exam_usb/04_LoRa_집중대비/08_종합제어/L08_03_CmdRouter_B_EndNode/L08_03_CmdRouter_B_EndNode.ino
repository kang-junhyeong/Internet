/*
 * ==================================================================
 * 코드명   : L08_03_CmdRouter_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 12·13장 프레임 명령 처리 + 7장 PWM/서보 + 14장 LoRa) — "종합 제어"
 * 구현 기능: 게이트웨이(116)의 프레임 명령을 장치별로 나눠 실행(명령 라우터)하고 결과 회신
 *            @GET#TEMP|HUMI|POT! → @TEMP#값! / @HUMI#값! / @POT#값!
 *            @LED#0|1! → 온보드 LED, @RGB#r,g,b! → RGB(0~255), @PWM#n! → 외부 LED 밝기(0~1023),
 *            @SERVO#n! → 서보 각도(0~180)  → 각각 @ACK#명령=값!
 *            @STATUS#0! → @STATUS#T=..,H=..,POT=..,LED=..,RGB=r/g/b,PWM=..,SV=..!
 *            범위 밖 @ERR#RANGE!, 모르는 명령 @ERR#CMD!, 센서 실패 @ERR#DHT!
 * 장/주차  : 7장 PWM·서보 + 9장 RGB + 14장 LoRa(DHT22) / 8주·13주
 * 출처     : original_code/CH07/CH07-04_Servo_Lib_book.txt (myServo.attach(pin,500,2400)),
 *            original_code/CH14/CH14-05_TxBiDirection_book.txt (DHT, 온보드 LED 부논리)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1, 3색 RGB LED(캐소드 공통)+220Ω 3, LED+220Ω 1, 서보(SG90) 1, 가변저항 1
 * 라이브러리: SoftwareSerial, Servo (코어 내장), DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 *            PWM LED (+)-220Ω-D8(GPIO15), (-)-GND      서보 신호-D7(GPIO13), VCC-VIN(5V), GND-GND
 *            DHT22 DATA-D4(GPIO2) (풀업 저항 있는 모듈. 대기 HIGH라 D4 부팅 조건도 만족, 읽을 때 온보드 LED가 깜빡일 수 있음)
 *            가변저항 가운데-A0     LED 명령 = 온보드 LED2 D0(GPIO16, 부논리. 보드에 없으면 3V3-220Ω-LED(+→-)-D0 로 외부 연결)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (게이트웨이에서) GET TEMP / LED 1 / RGB 255,0,0 / PWM 512 / SERVO 90 / STATUS
 * 예상 출력:
 *   [A 모니터]                                  [B 모니터]
 *   [송신] @GET#TEMP!                            [수신] @GET#TEMP! (RSSI -40)
 *   [수신] @TEMP#24.50!  → 온도 24.50 °C          [송신] @TEMP#24.50!
 *   [송신] @PWM#512!                             PWM LED → 512
 *   [수신] @ACK#PWM=512!                         [송신] @ACK#PWM=512!
 *   [송신] @SERVO#200!                           범위 오류
 *   [수신] @ERR#RANGE!                           [송신] @ERR#RANGE!
 *   [송신] @STATUS#0!                            [송신] @STATUS#T=24.50,H=40.10,POT=512,LED=1,RGB=255/0/0,PWM=512,SV=90!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀 (DHT는 D0(GPIO16) 금지 — 아래 검수 수정 참고)
 * 원본 대비: 신규. analogWriteRange(1023) 명시. RGB 값(0~255)은 ×4 해서 1023 범위로 출력
 * 주의     : D8(GPIO15)는 부팅 시 LOW 필요 — LED+저항이 GND로 연결되면 OK. D3(GPIO0) RGB 파랑은 부팅 시 HIGH 필요
 *            — 캐소드 공통 RGB(220Ω 경유 GND)는 보통 문제없음. 부팅이 안 되면 RGB 선을 뺐다가 리셋.
 * 검수 수정: DHT22 를 D0(GPIO16)→D4(GPIO2)로 이동, LED 명령을 D4 온보드 LED→D0 온보드 LED2 로 이동.
 *            (코어 3.1.2 pinMode(16, INPUT_PULLUP)은 아무 동작도 안 함 → DHT 라이브러리가 시작 신호 후 선을 놓지 못해 항상 NaN)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일

const int rLedPin = 5;       // D1 RGB 빨강
const int gLedPin = 4;       // D2 RGB 초록
const int bLedPin = 0;       // D3 RGB 파랑
#define PWM_PIN      D8      // PWM LED (GPIO15)
#define SERVO_PIN    D7      // 서보 (GPIO13)
#define DHT_PIN      2       // D4 DHT22 (GPIO2)  ※ D0(GPIO16) 사용 금지: INPUT_PULLUP 미지원으로 DHT 읽기 항상 실패
#define DHTType      DHT22
#define POT_PIN      A0      // 가변저항
#define LED_PIN      16      // LED 명령용 = 온보드 LED2 D0(GPIO16, 부논리)

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <Servo.h>
#include "DHT.h"
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

DHT dht(DHT_PIN, DHTType);
Servo myServo;               // 교재 객체 이름
String frameCmd = "";
String frameVal = "";

// 현재 장치 상태 (STATUS 응답용)
int ledState = 0;
int rgbR = 0, rgbG = 0, rgbB = 0;
int pwmValue = 0;
int servoAngle = 90;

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
  delay(300);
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

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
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

// 문자열이 숫자(0~9)로만 되어 있는지 — "abc".toInt()=0 이 되는 것 방지
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// RGB 출력 (0~255 입력 → 1023 범위로 4배)
void setRGB(int r, int g, int b) {
  rgbR = r; rgbG = g; rgbB = b;
  analogWrite(rLedPin, r * 4);
  analogWrite(gLedPin, g * 4);
  analogWrite(bLedPin, b * 4);
}

// 온도/습도 문자열 (실패 시 "ERR")
String readTemp() { float t = dht.readTemperature(); return isnan(t) ? "ERR" : String(t, 2); }
String readHumi() { float h = dht.readHumidity();    return isnan(h) ? "ERR" : String(h, 2); }

// 명령 라우터: 명령 이름에 따라 장치 함수로 나눠 처리하고 응답 프레임을 돌려줌
String routeCommand(String cmd, String val) {
  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "GET") {
    if (val == "TEMP") { String t = readTemp(); return (t == "ERR") ? makeFrame("ERR", "DHT") : makeFrame("TEMP", t); }
    if (val == "HUMI") { String h = readHumi(); return (h == "ERR") ? makeFrame("ERR", "DHT") : makeFrame("HUMI", h); }
    if (val == "POT")  return makeFrame("POT", String(analogRead(POT_PIN)));
    return makeFrame("ERR", "CMD");
  }
  if (cmd == "LED") {
    if (val != "0" && val != "1") return makeFrame("ERR", "RANGE");
    ledState = val.toInt();
    digitalWrite(LED_PIN, ledState ? LOW : HIGH);          // 온보드 LED 부논리
    Serial.println("LED → " + String(ledState));
    return makeFrame("ACK", "LED=" + val);
  }
  if (cmd == "RGB") {                                       // 값 "r,g,b"
    int c1 = val.indexOf(',');
    int c2 = val.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) return makeFrame("ERR", "RANGE");
    String rs = val.substring(0, c1), gs = val.substring(c1 + 1, c2), bs = val.substring(c2 + 1);
    if (!isNumber(rs) || !isNumber(gs) || !isNumber(bs)) return makeFrame("ERR", "RANGE");
    int r = rs.toInt(), g = gs.toInt(), b = bs.toInt();
    if (r > 255 || g > 255 || b > 255) return makeFrame("ERR", "RANGE");
    setRGB(r, g, b);
    Serial.println("RGB → " + val);
    return makeFrame("ACK", "RGB=" + val);
  }
  if (cmd == "PWM") {
    if (!isNumber(val) || val.toInt() > 1023) return makeFrame("ERR", "RANGE");
    pwmValue = val.toInt();
    analogWrite(PWM_PIN, pwmValue);
    Serial.println("PWM LED → " + val);
    return makeFrame("ACK", "PWM=" + val);
  }
  if (cmd == "SERVO") {
    if (!isNumber(val) || val.toInt() > 180) return makeFrame("ERR", "RANGE");
    servoAngle = val.toInt();
    myServo.write(servoAngle);
    Serial.println("서보 → " + val + "도");
    return makeFrame("ACK", "SERVO=" + val);
  }
  if (cmd == "STATUS") {
    String s = "T=" + readTemp() + ",H=" + readHumi() + ",POT=" + String(analogRead(POT_PIN))
             + ",LED=" + String(ledState) + ",RGB=" + String(rgbR) + "/" + String(rgbG) + "/" + String(rgbB)
             + ",PWM=" + String(pwmValue) + ",SV=" + String(servoAngle);
    return makeFrame("STATUS", s);
  }
  return makeFrame("ERR", "CMD");
  // ===== [명령 처리 끝] =====
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  analogWriteRange(1023);                     // PWM 범위 0~1023 명시 (코어 3.x 기본 255)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(PWM_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);                // 온보드 LED 끄기
  setRGB(0, 0, 0);
  analogWrite(PWM_PIN, 0);
  myServo.attach(SERVO_PIN, 500, 2400);       // 교재와 같은 펄스 범위
  myServo.write(servoAngle);
  dht.begin();
  Serial.println("명령 대기 중... (GET/LED/RGB/PWM/SERVO/STATUS)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    loraSend(rxAddress, makeFrame("ERR", "FRAME"));
    return;
  }
  String reply = routeCommand(frameCmd, frameVal);
  if (reply.startsWith(String(FRAME_START) + "ERR")) Serial.println("오류 응답");
  loraSend(rxAddress, reply);                 // 요청한 쪽 주소로 회신
}
