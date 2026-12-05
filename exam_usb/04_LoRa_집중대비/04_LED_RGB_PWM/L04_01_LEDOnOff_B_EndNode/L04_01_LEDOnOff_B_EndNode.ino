/*
 * ==================================================================
 * 코드명   : L04_01_LEDOnOff_B_EndNode
 * 분류     : [자체] 교재 실험 14-3 엔드노드("LED ON"/"LED OFF") 확장
 * 구현 기능: 엔드노드(B, 주소 115). 게이트웨이(116)에서 받은 평문 명령으로 LED 켜기/끄기 후 ACK 회신.
 *            LED ON / LED OFF   → 온보드 LED(D4, 부논리: LOW=켜짐)  — 교재 14-3과 같은 문자열
 *            LED2 ON / LED2 OFF → 외부 LED(D7, 정논리: HIGH=켜짐)
 *            ALL ON / ALL OFF   → 둘 다 · STATUS → 현재 상태 회신
 *            회신: 성공 @ACK#<명령>!  /  모르는 명령 @ERR#UNKNOWN!  /  상태 @STATE#LED=ON,LED2=OFF!
 *            대소문자 구분 안 함 ("led on"도 동작)
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 13주
 * 출처     : original_code/CH14/CH14-05_TxBiDirection_book.txt (LED ON/OFF 분기),
 *            LORA_PROTOCOL.md §3 공통 코드 블록, §4 ACK 방식
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 220Ω 저항 1   (짝: L04_01_LEDOnOff_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치            | NodeMCU 핀           |
 *            | LoRa TXD        | D6 (GPIO12)          |
 *            | LoRa RXD        | D5 (GPIO14)          |
 *            | LoRa VDD / GND  | 3V3 / GND (5V 금지)  |
 *            | 외부 LED (+)    | D7 (GPIO13) → 220Ω → LED → GND |
 *            | 온보드 LED      | D4 (GPIO2) 보드 내장, LOW=켜짐 |
 * 시리얼   : 115200 bps (이 보드는 입력 없음, 동작 확인용 출력만)
 * 입력 예시: (A 모니터에서) LED ON / LED OFF / LED2 ON / ALL OFF / STATUS
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > LED2 ON                               [수신] LED2 ON (보낸 주소 116, RSSI -42)
 *   [송신] LED2 ON                          외부 LED(D7) 켜기
 *   [수신] @ACK#LED2 ON! (RSSI -40)         [송신] @ACK#LED2 ON!
 *   결과: 성공 → LED2 ON
 *   > STATUS                                [수신] STATUS (보낸 주소 116, RSSI -42)
 *   [송신] STATUS                           [송신] @STATE#LED=OFF,LED2=ON!
 *   [수신] @STATE#LED=OFF,LED2=ON! (RSSI -40)
 *   STATE : LED=OFF,LED2=ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED 핀, 명령 문자열(CMD_...)
 * 원본 대비: 교재는 LED 명령에 응답 없음 → ACK 회신 추가, 외부 LED·ALL·STATUS 추가,
 *            공통 블록 loraReceive() 사용(+RCV 파싱·trim)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int ledPin    = LED_BUILTIN;  // D4(GPIO2) 온보드 LED (부논리)
const int extLedPin = 13;           // D7(GPIO13) 외부 LED (정논리)
const String CMD_LED_ON   = "LED ON";    // 교재 14-3 문자열
const String CMD_LED_OFF  = "LED OFF";
const String CMD_LED2_ON  = "LED2 ON";
const String CMD_LED2_OFF = "LED2 OFF";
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

boolean ledState = false;     // 온보드 LED 상태 (true=켜짐)
boolean led2State = false;    // 외부 LED 상태

// 온보드 LED 켜기/끄기 (부논리 주의: LOW가 켜짐)
void setLed(boolean on) {
  ledState = on;
  digitalWrite(ledPin, on ? LOW : HIGH);
  Serial.println(on ? "온보드 LED 켜기" : "온보드 LED 끄기");
}

// 외부 LED 켜기/끄기 (정논리)
void setLed2(boolean on) {
  led2State = on;
  digitalWrite(extLedPin, on ? HIGH : LOW);
  Serial.println(on ? "외부 LED(D7) 켜기" : "외부 LED(D7) 끄기");
}

// ===== [시험 수정 구간: 명령 처리] =====
// 받은 명령 실행 후 A로 회신
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  String reply = "";
  if (rx.equalsIgnoreCase(CMD_LED_ON))       { setLed(true);   reply = "@ACK#" + CMD_LED_ON + "!"; }
  else if (rx.equalsIgnoreCase(CMD_LED_OFF)) { setLed(false);  reply = "@ACK#" + CMD_LED_OFF + "!"; }
  else if (rx.equalsIgnoreCase(CMD_LED2_ON)) { setLed2(true);  reply = "@ACK#" + CMD_LED2_ON + "!"; }
  else if (rx.equalsIgnoreCase(CMD_LED2_OFF)){ setLed2(false); reply = "@ACK#" + CMD_LED2_OFF + "!"; }
  else if (rx.equalsIgnoreCase("ALL ON"))    { setLed(true);  setLed2(true);  reply = "@ACK#ALL ON!"; }
  else if (rx.equalsIgnoreCase("ALL OFF"))   { setLed(false); setLed2(false); reply = "@ACK#ALL OFF!"; }
  else if (rx.equalsIgnoreCase("STATUS")) {
    reply = "@STATE#LED=" + String(ledState ? "ON" : "OFF") + ",LED2=" + String(led2State ? "ON" : "OFF") + "!";
  }
  else {
    Serial.println("알 수 없는 명령");
    reply = "@ERR#UNKNOWN!";
  }
  loraSend(PEER_ADDRESS, reply);   // 결과 회신
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(extLedPin, OUTPUT);
  digitalWrite(ledPin, HIGH);     // 온보드 LED 끄기(부논리)
  digitalWrite(extLedPin, LOW);   // 외부 LED 끄기
  loraSetup();                    // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();      // +RCV 데이터만 꺼냄 (+OK 등은 "")
  if (rx.length() > 0) processRx(rx);
}
