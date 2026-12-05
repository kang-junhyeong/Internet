/*
 * ==================================================================
 * 코드명   : L04_06_Servo_B_EndNode
 * 분류     : [자체] 교재 7장 서보(Servo 라이브러리) + 프레임 + 14장 LoRa 결합 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). "@SERVO#0~180!" 을 받아 서보 각도 설정 후 회신.
 *            강의 [실습 4]와 같이 myServo.attach(servoPin,500,2400).
 *            회신: @ACK#SERVO=각도! / @ERR#FRAME! / @ERR#UNKNOWN! / @ERR#FORMAT! / @ERR#RANGE!
 * 장/주차  : 14장 LoRa + 7장 아날로그 출력(서보) / 7주·13주
 * 출처     : original_code/CH07/CH07-04_Servo_Lib_lec.txt, CH14/CH14-05_TxBiDirection_book.txt,
 *            LORA_PROTOCOL.md §3·§4·§5(서보 D7)
 * 준비 부품: NodeMCU 1, RYLR896 1, SG90 서보 1   (짝: L04_06_Servo_A_Gateway)
 * 라이브러리: SoftwareSerial, Servo (둘 다 코어 내장)
 * 핀 연결  :
 *            | 장치            | NodeMCU 핀                  |
 *            | LoRa TXD        | D6 (GPIO12)                 |
 *            | LoRa RXD        | D5 (GPIO14)                 |
 *            | LoRa VDD        | 3V3                         |
 *            | 서보 신호(주황) | D7 (GPIO13)                 |
 *            | 서보 VCC(빨강)  | Vin(5V, USB) 권장           |
 *            | 서보 GND(갈색)  | GND                         |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) 90 / @SERVO#0! / @SERVO#180! / @SERVO#abc!
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > 180                                   [수신] @SERVO#180! (보낸 주소 116, RSSI -40)
 *   [송신] @SERVO#180!                      서보 각도 = 180
 *   [수신] @ACK#SERVO=180! (RSSI -39)       [송신] @ACK#SERVO=180!
 *   결과: 성공 → SERVO=180
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 서보 핀, 펄스 폭(500/2400), 각도 범위
 * 원본 대비: 강의 [실습 4] 가변저항 입력 → LoRa 프레임 입력으로 교체 (attach 인자는 원본 그대로)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : 서보를 3V3에 물리면 LoRa 전원이 흔들려 리셋/통신 오류 가능 → 서보 VCC는 Vin(5V)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int servoPin = 13;          // D7 서보에 연결된 핀 번호
const int SERVO_MIN_US = 500;     // 0도 펄스 폭(us) — 강의 attach(servoPin,500,2400)
const int SERVO_MAX_US = 2400;    // 180도 펄스 폭(us)
const int ANGLE_MAX = 180;        // 최대 각도
const String FRAME_START = "@";
const String FRAME_SEP   = "#";
const String FRAME_END   = "!";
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

#include <Servo.h> //서보 라이브러리 삽입
Servo myServo;     // myServo 객체 생성
int pos = 90;      // 현재 서보 각도

String frameName = "";    // 프레임 이름
String frameValue = "";   // 프레임 값

// "@이름#값!" 이면 true, frameName/frameValue 에 저장
boolean parseFrame(String s) {
  if (!s.startsWith(FRAME_START) || !s.endsWith(FRAME_END)) return false;
  int sep = s.indexOf(FRAME_SEP, FRAME_START.length());
  if (sep < 0) return false;
  frameName  = s.substring(FRAME_START.length(), sep);
  frameValue = s.substring(sep + FRAME_SEP.length(), s.length() - FRAME_END.length());
  frameName.trim();  frameName.toUpperCase();
  frameValue.trim();
  return true;
}

// 문자열이 정수인지 (맨 앞 - 허용)
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (i == 0 && c == '-' && s.length() > 1) continue;
    if (c < '0' || c > '9') return false;
  }
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    Serial.println("프레임 오류: @SERVO#각도! 형식이 아님");
    loraSend(PEER_ADDRESS, "@ERR#FRAME!");
    return;
  }
  if (frameName != "SERVO") {
    Serial.println("알 수 없는 이름: " + frameName);
    loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
    return;
  }
  if (!isNumber(frameValue)) {
    Serial.println("형식 오류: 숫자가 아님");
    loraSend(PEER_ADDRESS, "@ERR#FORMAT!");
    return;
  }
  long a = frameValue.toInt();
  if (a < 0 || a > ANGLE_MAX || frameValue.length() > 4) {
    Serial.println("범위 오류: 0~" + String(ANGLE_MAX));
    loraSend(PEER_ADDRESS, "@ERR#RANGE!");
    return;
  }
  pos = (int)a;
  myServo.write(pos);                       // 서보 각도 설정
  Serial.println("서보 각도 = " + String(pos));
  loraSend(PEER_ADDRESS, "@ACK#SERVO=" + String(pos) + "!");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(servoPin, OUTPUT);                            // servo를 출력으로 설정
  myServo.attach(servoPin, SERVO_MIN_US, SERVO_MAX_US); // 강의 원본 attach(servoPin,500,2400)
  myServo.write(pos);                                   // 시작 각도 90도
  loraSetup();                                          // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
