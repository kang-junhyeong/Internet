/*
 * ==================================================================
 * 코드명   : L04_04_PWM_B_EndNode
 * 분류     : [자체] 교재 7장 PWM + 12·13장 프레임(@이름#값!) + 14장 LoRa 결합 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). "@PWM#0~1023!" 프레임을 받아 외부 LED(D7) 밝기를 PWM으로 설정.
 *            analogWriteRange(1023) 명시 (ESP8266 코어 3.x 기본은 255).
 *            검사: 프레임 모양(@…#…!) → 이름(PWM 또는 LEDPWM) → 값이 숫자인지 → 0~1023 범위
 *            회신: @ACK#PWM=값! / @ERR#FRAME!(프레임 아님) / @ERR#UNKNOWN!(이름 다름)
 *                  @ERR#FORMAT!(숫자 아님) / @ERR#RANGE!(0~1023 밖)
 * 장/주차  : 14장 LoRa + 7장 아날로그 출력(PWM) / 7주·13주
 * 출처     : original_code/CH07/CH07-02_VarR_PWM_LED_lec.txt, CH14/CH14-05_TxBiDirection_book.txt,
 *            survey/TASKS.md 13.png(!LEDPWM@0~1023#), LORA_PROTOCOL.md §3·§4
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 220Ω   (짝: L04_04_PWM_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : (D5는 LoRa가 쓰므로 PWM LED는 D7 — LORA_PROTOCOL §5)
 *            | 장치          | NodeMCU 핀                      |
 *            | LoRa TXD      | D6 (GPIO12)                     |
 *            | LoRa RXD      | D5 (GPIO14)                     |
 *            | LoRa VDD      | 3V3                             |
 *            | LED (+)       | D7 (GPIO13) → 220Ω → LED → GND  |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) 512 / @PWM#0! / @PWM#1023! / @PWM#abc! / @PWM#-5!
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > 1023                                  [수신] @PWM#1023! (보낸 주소 116, RSSI -40)
 *   [송신] @PWM#1023!                       LED 밝기 PWM = 1023
 *   [수신] @ACK#PWM=1023! (RSSI -39)        [송신] @ACK#PWM=1023!
 *   결과: 성공 → PWM=1023
 *   > @PWM#abc!                             [수신] @PWM#abc! …
 *   [송신] @PWM#abc!                        형식 오류: 숫자가 아님
 *   [수신] @ERR#FORMAT! (RSSI -39)          [송신] @ERR#FORMAT!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED 핀, PWM 최대값, 프레임 문자
 * 원본 대비: 교재·강의에 LoRa PWM 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int ledPin = 13;            // D7(GPIO13) PWM LED
const int PWM_MAX = 1023;         // analogWriteRange 와 같은 값 (0~1023)
const String FRAME_START = "@";   // 프레임 시작 문자
const String FRAME_SEP   = "#";   // 이름/값 구분 문자
const String FRAME_END   = "!";   // 프레임 끝 문자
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

String frameName = "";    // 프레임에서 꺼낸 이름 (예: PWM)
String frameValue = "";   // 프레임에서 꺼낸 값   (예: 512)
int pwmValue = 0;         // 현재 PWM 값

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

// 문자열이 정수인지 (맨 앞 - 허용 → 음수는 범위 오류로 처리)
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
    Serial.println("프레임 오류: @PWM#값! 형식이 아님");
    loraSend(PEER_ADDRESS, "@ERR#FRAME!");
    return;
  }
  if (frameName != "PWM" && frameName != "LEDPWM") {
    Serial.println("알 수 없는 이름: " + frameName);
    loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
    return;
  }
  if (!isNumber(frameValue)) {
    Serial.println("형식 오류: 숫자가 아님");
    loraSend(PEER_ADDRESS, "@ERR#FORMAT!");
    return;
  }
  long v = frameValue.toInt();
  if (v < 0 || v > PWM_MAX || frameValue.length() > 5) {
    Serial.println("범위 오류: 0~" + String(PWM_MAX));
    loraSend(PEER_ADDRESS, "@ERR#RANGE!");
    return;
  }
  pwmValue = (int)v;
  analogWrite(ledPin, pwmValue);                 // PWM으로 LED 밝기 변경
  Serial.println("LED 밝기 PWM = " + String(pwmValue));
  loraSend(PEER_ADDRESS, "@ACK#PWM=" + String(pwmValue) + "!");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(PWM_MAX);   // PWM 범위 0~1023 (코어 3.x 기본 255 → 반드시 명시)
  pinMode(ledPin, OUTPUT);
  analogWrite(ledPin, 0);      // 시작은 꺼짐
  loraSetup();                 // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
