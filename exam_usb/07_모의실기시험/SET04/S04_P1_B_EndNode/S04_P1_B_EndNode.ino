/*
 * ==================================================================
 * 코드명   : S04_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET04 문제 1 (B 보드 = 실행측)  ※ 과제 13주(1) 프레임 → LoRa 변형
 * 구현 기능: A(401)에서 온 !CMD@VAL# 프레임 실행 후 회신
 *            !LED@ON# / !LED@OFF#  → LED PWM 1023 / 0          → !ACK@LED#
 *            !LEDPWM@0~1023#       → LED 밝기                  → !ACK@LEDPWM#  (범위 밖 !ERR@RANGE#)
 *            !RGB@RED|GREEN|BLUE|WHITE|OFF# → RGB 색            → !ACK@RGB#     (모르는 색 !ERR@VALUE#)
 *            !SERVO@0~180#         → 서보 각도                 → !ACK@SERVO#   (범위 밖 !ERR@RANGE#)
 *            !GET@STATE#           → !STATE@LED=n,RGB=색,SERVO=각도#
 *            그 외 명령 !ERR@CMD# / 프레임 형식 오류 !ERR@FRAME#
 * 장/주차  : 14장 LoRa / 13주 + 12·13장 프레임 + 7장 PWM·서보 + 4장 RGB
 * 출처     : 자체 작성 — SET04/PROBLEM.md, task/13.png(과제 13주(1)), LORA_PROTOCOL.md §3·§4,
 *            교수님 sendData()/AT 순서, 서보 attach(13,500,2400)는 강의 7주 [실습 4]
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 220Ω, RGB LED(캐소드 공통) 1 + 220Ω 3, SG90 서보 1   (상대: S04_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장), Servo(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통-GND
 *            서보 신호(주황)-D7(GPIO13), 빨강-VIN, 갈색-GND
 *            LED(+)-220Ω-D8(GPIO15), LED(-)-GND   ※ D5는 LoRa가 사용 → LED를 D8로 이동 (D8은 부팅 시 LOW 필요 — LED→GND 연결은 문제없음)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 402 / 상대 401 / NETWORKID 6 / 920.9MHz
 * 입력 예시/예상 출력:
 *   [B 모니터] [수신] !SERVO@45# (RSSI -40) → [실행] SERVO 45도 → [송신] !ACK@SERVO#
 *              [수신] !GET@STATE#           → [송신] !STATE@LED=0,RGB=OFF,SERVO=45#
 *   B 모니터에 프레임 직접 입력 → LoRa 없이 실행 테스트 (회신은 B 모니터에만 출력)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, 프레임 문자, 서보 펄스 폭, 색 이름
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   402     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 401     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '!'
#define FRAME_SEP   '@'
#define FRAME_END   '#'
#define LED_PIN   D8         // 외부 LED (PWM)
#define RED_PIN   D1
#define GREEN_PIN D2
#define BLUE_PIN  D3
#define LED_ON  HIGH         // RGB 캐소드 공통
#define LED_OFF LOW
const int servoPin = 13;     // D7(GPIO13)
const int SERVO_MIN_US = 500;    // 강의 attach(servoPin,500,2400)
const int SERVO_MAX_US = 2400;
// ===== [수정 구간 끝] =====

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

// 상대에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄에서 데이터만 꺼냄 (길이 필드 사용). +RCV가 아니면 ""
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


#include <Servo.h>
Servo myServo;

String frameCmd = "";
String frameVal = "";
int ledValue = 0;            // 현재 LED PWM 값
String rgbName = "OFF";      // 현재 RGB 색
int servoAngle = 90;         // 현재 서보 각도

// 프레임 분석: !CMD@VAL# 이면 frameCmd/frameVal 채우고 true
bool parseFrame(String f) {
  f.trim();
  int len = f.length();
  if (len < 4) return false;
  if (f.charAt(0) != FRAME_START || f.charAt(len - 1) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep > len - 2) return false;
  if (f.indexOf(FRAME_SEP, sep + 1) >= 0) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, len - 1);
  return true;
}

// 문자열이 0 이상 정수인지
bool isInteger(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (s.charAt(i) < '0' || s.charAt(i) > '9') return false;
  }
  return true;
}

// 회신 프레임 만들기
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// RGB LED 표시
void RGBLED_Display(int r, int g, int b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// ===== [시험 수정 구간: 명령 처리] =====
// 프레임 실행 → 회신 프레임 반환
String executeFrame(String f) {
  if (!parseFrame(f)) return makeFrame("ERR", "FRAME");
  if (frameCmd == "LED") {
    if (frameVal == "ON") ledValue = 1023;
    else if (frameVal == "OFF") ledValue = 0;
    else return makeFrame("ERR", "VALUE");
    analogWrite(LED_PIN, ledValue);          // ON/OFF 도 analogWrite 로 (PWM 과 섞어 써도 안전)
    Serial.println("[실행] LED " + frameVal + " (PWM " + String(ledValue) + ")");
    return makeFrame("ACK", "LED");
  }
  if (frameCmd == "LEDPWM") {
    if (!isInteger(frameVal)) return makeFrame("ERR", "VALUE");
    int v = frameVal.toInt();
    if (v < 0 || v > 1023) return makeFrame("ERR", "RANGE");
    ledValue = v;
    analogWrite(LED_PIN, ledValue);
    Serial.println("[실행] LEDPWM " + String(ledValue));
    return makeFrame("ACK", "LEDPWM");
  }
  if (frameCmd == "RGB") {
    if (frameVal == "RED") RGBLED_Display(1, 0, 0);
    else if (frameVal == "GREEN") RGBLED_Display(0, 1, 0);
    else if (frameVal == "BLUE") RGBLED_Display(0, 0, 1);
    else if (frameVal == "WHITE") RGBLED_Display(1, 1, 1);
    else if (frameVal == "OFF") RGBLED_Display(0, 0, 0);
    else return makeFrame("ERR", "VALUE");
    rgbName = frameVal;
    Serial.println("[실행] RGB " + rgbName);
    return makeFrame("ACK", "RGB");
  }
  if (frameCmd == "SERVO") {
    if (!isInteger(frameVal)) return makeFrame("ERR", "VALUE");
    int a = frameVal.toInt();
    if (a < 0 || a > 180) return makeFrame("ERR", "RANGE");
    servoAngle = a;
    myServo.write(servoAngle);
    Serial.println("[실행] SERVO " + String(servoAngle) + "도");
    return makeFrame("ACK", "SERVO");
  }
  if (frameCmd == "GET" && frameVal == "STATE") {
    return makeFrame("STATE", "LED=" + String(ledValue) + ",RGB=" + rgbName + ",SERVO=" + String(servoAngle));
  }
  return makeFrame("ERR", "CMD");
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);              // PWM 0~1023 (코어 3.x 기본 255)
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  myServo.attach(servoPin, SERVO_MIN_US, SERVO_MAX_US);
  myServo.write(servoAngle);           // 시작 90도
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[B] 프레임 대기 중");
}

void loop() {
  // 1) A 프레임 수신 → 실행 → 회신
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    String reply = executeFrame(rx);
    loraSend(PEER_ADDRESS, reply);
  }

  // 2) 로컬 테스트: B 모니터에 프레임 직접 입력 (회신은 출력만)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬] " + cmd + " → " + executeFrame(cmd));
  }
}
