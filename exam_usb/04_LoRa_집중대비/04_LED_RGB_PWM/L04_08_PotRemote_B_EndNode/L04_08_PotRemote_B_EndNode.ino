/*
 * ==================================================================
 * 코드명   : L04_08_PotRemote_B_EndNode
 * 분류     : [자체] 교재 7장 가변저항→PWM/서보 실습을 LoRa 원격으로 (출력 측 = 엔드노드)
 * 구현 기능: 엔드노드(B, 주소 115). "@POT#0~1023!" 을 받으면
 *              외부 LED(D7) 밝기 = 값 그대로 (analogWriteRange(1023))
 *              서보(D8) 각도   = map(값, 0, 1023, 0, 180)
 *            "STATUS" 를 받으면 @STATUS#PWM=..,SERVO=..! 회신.
 *            POT 값마다 ACK를 보내면 A의 다음 전송과 충돌하기 쉬워 기본은 회신 안 함 (REPLY_ACK=false).
 *            범위를 벗어난 값/숫자가 아닌 값은 무시하고 시리얼에 오류 출력.
 * 장/주차  : 14장 LoRa + 7장 PWM·서보 / 7주·13주
 * 출처     : original_code/CH07/CH07-02_VarR_PWM_LED_lec.txt, CH07/CH07-04_Servo_Lib_lec.txt,
 *            LORA_PROTOCOL.md §3·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, LED+220Ω 1, SG90 서보 1   (짝: L04_08_PotRemote_A_Gateway)
 * 라이브러리: SoftwareSerial, Servo (코어 내장)
 * 핀 연결  : (LED와 서보를 함께 쓰므로 서보를 D8로 — §5 표의 "서보 D7"에서 이동)
 *            | 장치            | NodeMCU 핀                        |
 *            | LoRa TXD / RXD  | D6 (GPIO12) / D5 (GPIO14)         |
 *            | LoRa VDD        | 3V3                               |
 *            | LED (+)         | D7 (GPIO13) → 220Ω → LED → GND    |
 *            | 서보 신호       | D8 (GPIO15), VCC=Vin(5V), GND     |
 *            (서보만 쓰는 문제면 servoPin=13(D7), USE_LED=false 로)
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 보드의 가변저항을 돌림)
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   가변저항 = 1023                         [수신] @POT#1023! (보낸 주소 116, RSSI -41)
 *   [송신] @POT#1023!                       LED PWM = 1023, 서보 = 180도
 *   가변저항 = 260                          [수신] @POT#260! (보낸 주소 116, RSSI -41)
 *   [송신] @POT#260!                        LED PWM = 260, 서보 = 45도
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED/서보 핀, USE_LED/USE_SERVO, REPLY_ACK
 * 원본 대비: 강의 [실습 2] analogWrite(ledPin, getVarR), [실습 4] map(adc,0,1023,0,180) 그대로 사용,
 *            입력만 LoRa 수신 값으로 교체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D8(GPIO15)는 부팅 시 LOW 필요 — 서보 신호선은 보통 문제 없음. 서보 전원은 Vin(5V).
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int ledPin   = 13;            // D7 PWM LED
const int servoPin = 15;            // D8 서보
const boolean USE_LED   = true;     // LED 밝기 제어 사용
const boolean USE_SERVO = true;     // 서보 제어 사용
const boolean REPLY_ACK = false;    // true: POT 받을 때마다 @ACK#POT=값! 회신 (충돌 주의)
const String POT_NAME = "POT";      // 프레임 이름 (A 와 같아야 함)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== 공통 코드 블록 끝 =====

#include <Servo.h>
Servo myServo;          // 서보 객체
int pwmValue = 0;       // 현재 LED PWM 값
int pos = 0;            // 현재 서보 각도

// 문자열이 0 이상 정수인지
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s.charAt(i) < '0' || s.charAt(i) > '9') return false;
  }
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  String head = "@" + POT_NAME + "#";
  if (rx.startsWith(head) && rx.endsWith("!")) {
    String v = rx.substring(head.length(), rx.length() - 1);
    v.trim();
    if (!isNumber(v) || v.length() > 4 || v.toInt() > 1023) {
      Serial.println("값 오류 (0~1023 아님) → 무시");
      return;
    }
    int adc = v.toInt();
    pwmValue = adc;
    pos = map(adc, 0, 1023, 0, 180);              // 읽어들인 값을 0~180사이로 매핑 (강의 실습 4)
    if (USE_LED)   analogWrite(ledPin, pwmValue);  // PWM으로 LED 밝기 변경 (강의 실습 2)
    if (USE_SERVO) myServo.write(pos);
    Serial.println("LED PWM = " + String(pwmValue) + ", 서보 = " + String(pos) + "도");
    if (REPLY_ACK) loraSend(PEER_ADDRESS, "@ACK#POT=" + String(adc) + "!");
  }
  else if (rx.equalsIgnoreCase("STATUS")) {
    loraSend(PEER_ADDRESS, "@STATUS#PWM=" + String(pwmValue) + ",SERVO=" + String(pos) + "!");
  }
  else {
    Serial.println("알 수 없는 메시지 → 무시");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);              // 또는 analogWriteResolution(10) 10비트 해상도
  if (USE_LED) {
    pinMode(ledPin, OUTPUT);
    analogWrite(ledPin, 0);
  }
  if (USE_SERVO) {
    pinMode(servoPin, OUTPUT);
    myServo.attach(servoPin, 500, 2400); // 강의 원본 펄스 폭
    myServo.write(pos);
  }
  loraSetup();                         // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
