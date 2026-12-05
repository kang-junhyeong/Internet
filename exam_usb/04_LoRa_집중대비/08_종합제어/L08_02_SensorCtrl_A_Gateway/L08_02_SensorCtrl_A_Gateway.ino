/*
 * ==================================================================
 * 코드명   : L08_02_SensorCtrl_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 7장 PWM + 9장 RGB + 14장 LoRa 결합)
 * 구현 기능: 엔드노드(115)의 "@SENS#가변저항,온도!" 수신 →
 *            가변저항 값(0~1023)으로 LED 밝기(analogWrite), 온도로 RGB 색 결정
 *            (온도 < TEMP_LOW: BLUE, TEMP_LOW~TEMP_HIGH: GREEN, > TEMP_HIGH: RED, 오류: OFF)
 *            결과를 "@STATE#PWM=값,RGB=색!" 으로 엔드노드에 회신
 * 장/주차  : 7장 PWM + 8·9장 RGB + 14장 LoRa / 8주·13주
 * 출처     : original_code/CH09/CH09-05_RGBTicker100ms_book.txt (RGB 핀 D1/D2/D3, RGBLED_Display),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 220Ω, 3색 RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            LED (+)-220Ω-D7(GPIO13), (-)-GND   (D5는 LoRa라 교재 외부 LED 핀 D5 대신 D7)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (입력 없음 — 엔드노드 센서값으로 자동 제어)
 * 예상 출력:
 *   [A 모니터]                                         [B 모니터]
 *   [수신] @SENS#512,24.50! (RSSI -40)                  [송신] @SENS#512,24.50!
 *   가변저항 512 → LED PWM 512 / 온도 24.50 → RGB GREEN
 *   [송신] @STATE#PWM=512,RGB=GREEN!                    [수신] @STATE#PWM=512,RGB=GREEN!
 *   [수신] @SENS#1023,29.10! (RSSI -41)                 → 게이트웨이 장치 상태: PWM=512,RGB=GREEN
 *   가변저항 1023 → LED PWM 1023 / 온도 29.10 → RGB RED
 *   [송신] @STATE#PWM=1023,RGB=RED!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 온도 기준값, LED/RGB 핀, 밝기 반전 여부
 * 원본 대비: 신규. analogWriteRange(1023) 명시(코어 3.x 기본 255)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define LED_PIN      D7      // PWM LED
const int rLedPin = 5;       // D1 빨강
const int gLedPin = 4;       // D2 초록
const int bLedPin = 0;       // D3 파랑
const float TEMP_LOW  = 20.0;   // 이 온도 미만이면 BLUE
const float TEMP_HIGH = 28.0;   // 이 온도 초과면 RED (사이면 GREEN)
#define PWM_INVERT   false      // true: 가변저항을 올리면 LED가 어두워짐

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";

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

// RGB 색 출력 (r, g, b 각각 켜기/끄기)
void setRGB(int r, int g, int b) {
  digitalWrite(rLedPin, r);
  digitalWrite(gLedPin, g);
  digitalWrite(bLedPin, b);
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  analogWriteRange(1023);              // PWM 범위 0~1023 (가변저항 값과 같게)
  pinMode(LED_PIN, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWrite(LED_PIN, 0);
  setRGB(LOW, LOW, LOW);
  Serial.println("엔드노드 센서값 대기 중... (LED=가변저항, RGB=온도)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx) || frameCmd != "SENS") return;

  // 값 분리 "가변저항,온도"
  int comma = frameVal.indexOf(',');
  if (comma < 0) return;
  int pot = frameVal.substring(0, comma).toInt();
  String tempText = frameVal.substring(comma + 1);

  // ===== [시험 수정 구간: 제어 규칙] =====
  pot = constrain(pot, 0, 1023);
  int pwm = PWM_INVERT ? (1023 - pot) : pot;
  analogWrite(LED_PIN, pwm);                   // LED 밝기

  String color = "OFF";
  if (tempText != "ERR" && tempText != "-") {
    float temp = tempText.toFloat();
    if (temp < TEMP_LOW)       { setRGB(LOW, LOW, HIGH); color = "BLUE"; }
    else if (temp > TEMP_HIGH) { setRGB(HIGH, LOW, LOW); color = "RED"; }
    else                       { setRGB(LOW, HIGH, LOW); color = "GREEN"; }
  } else {
    setRGB(LOW, LOW, LOW);                     // 온도 없음/오류 → 끄기
  }
  // ===== [제어 규칙 끝] =====

  Serial.println("가변저항 " + String(pot) + " → LED PWM " + String(pwm) + " / 온도 " + tempText + " → RGB " + color);
  loraSend(rxAddress, makeFrame("STATE", "PWM=" + String(pwm) + ",RGB=" + color));
}
