/*
 * ==================================================================
 * 코드명   : CH14_X01_AT_ConfigChecker
 * 분류     : [자체] 보충 — LoRa 모듈 설정 점검기 (수업 sendData() 구조 사용)
 * 구현 기능: (1) 수정 구간의 값으로 LoRa 모듈 설정(APPLY_CONFIG = true일 때)
 *            (2) AT, AT+ADDRESS?, AT+NETWORKID?, AT+BAND?, AT+PARAMETER?, AT+IPR?, AT+VER? 차례로 보내고
 *                응답 출력 + 기대값과 비교해 [OK]/[확인필요] 표시
 *            (3) 이후 시리얼 모니터에 AT 명령을 직접 입력하면 모듈로 전달(줄 끝 자동 \r\n), "check" 입력 시 재점검
 * 장/주차  : 14장 LoRa / 13주 (보충)
 * 출처     : 자체 제작. AT 명령 표: survey/CH14_LoRa.md §8 (강의 p.14~23, 교재 p.413~417)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR" (둘 다 됨, trim 후 \r\n 붙여 보냄)
 * 입력 예시: check  /  AT+SEND=116,5,HELLO  /  AT+CRFOP?
 * 예상 출력: >> AT+ADDRESS?
 *            +ADDRESS=115
 *            [OK] 주소 115
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS, NETWORK_ID, BAND, PARAMETER, APPLY_CONFIG
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 (모듈 TXD)
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 (모듈 RXD)
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

// ===== [시험 수정 구간] =====
const bool   APPLY_CONFIG = true;          // true: 아래 값으로 먼저 설정 / false: 조회만
const String MY_ADDRESS   = "115";         // 이 보드 주소 (상대 보드는 116 등 다르게)
const String NETWORK_ID   = "6";           // 두 보드 같게
const String BAND         = "920900000";   // 두 보드 같게 (920.9MHz)
const String PARAMETER    = "10,7,1,7";    // 두 보드 같게 (SF10, 125kHz, CR1, 프리앰블7)
const int    AT_TIMEOUT   = 300;           // 응답 대기(ms)
// ===== [수정 구간 끝] =====

#define DEBUG true // LoRa 응답 디버깅 용도

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (수업 코드와 같은 함수)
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

// 명령 하나를 보내고 응답에 기대 문자열이 있는지 표시
void checkItem(String cmd, String expect, String label) {
  Serial.println(">> " + cmd);
  String res = sendData(cmd + "\r\n", AT_TIMEOUT, DEBUG);
  if (res.length() == 0) {
    Serial.println("   (응답 없음) → 배선 TXD-D6/RXD-D5, 3.3V, 115200 확인");
  }
  if (expect.length() > 0) {
    if (res.indexOf(expect) >= 0) Serial.println("[OK] " + label);
    else {
      String e = expect;
      e.trim();                       // 출력용으로 \r 제거
      Serial.println("[확인필요] " + label + "  (기대: " + e + ")");
    }
  }
  Serial.println();
}

// 설정값 적용 (APPLY_CONFIG = true 일 때)
void applyConfig() {
  Serial.println("=== 설정 적용 ===");
  sendData("AT\r\n", AT_TIMEOUT, DEBUG);
  sendData("AT+PARAMETER=" + PARAMETER + "\r\n", AT_TIMEOUT, DEBUG);
  sendData("AT+BAND=" + BAND + "\r\n", AT_TIMEOUT, DEBUG);
  sendData("AT+ADDRESS=" + MY_ADDRESS + "\r\n", AT_TIMEOUT, DEBUG);
  sendData("AT+NETWORKID=" + NETWORK_ID + "\r\n", AT_TIMEOUT, DEBUG);
  Serial.println();
}

// 현재 설정 조회 + 기대값 비교
void checkAll() {
  Serial.println("=== LoRa 설정 점검 ===");
  checkItem("AT", "+OK", "UART 연결");
  // 기대값 끝의 "\r" = 응답 줄 끝 (예: 주소 11 이 +ADDRESS=115 에 잘못 맞는 것 방지)
  checkItem("AT+ADDRESS?", "+ADDRESS=" + MY_ADDRESS + "\r", "주소 " + MY_ADDRESS);
  checkItem("AT+NETWORKID?", "=" + NETWORK_ID + "\r", "네트워크 ID " + NETWORK_ID);   // 응답은 +NETWORKID= 또는 +NETWORK=
  checkItem("AT+BAND?", "+BAND=" + BAND + "\r", "주파수 " + BAND);
  checkItem("AT+PARAMETER?", "+PARAMETER=" + PARAMETER + "\r", "RF 파라미터 " + PARAMETER);
  checkItem("AT+IPR?", "+IPR=115200\r", "UART 속도 115200");
  checkItem("AT+VER?", "", "펌웨어 버전");
  Serial.println("=== 점검 끝: AT 명령 직접 입력 가능, 'check' = 다시 점검 ===");
}

// 초기화
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  delay(500);
  Serial.println();
  if (APPLY_CONFIG) applyConfig();
  checkAll();
}

// 반복: 모니터 입력 → 모듈 전달 / 모듈 출력 → 모니터
void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();                     // '\r' 제거 (줄 끝 설정 무관)
    if (line.length() > 0) {
      if (line == "check" || line == "CHECK") {
        checkAll();
      } else {
        Serial.println(">> " + line);
        Serial2.print(line + "\r\n"); // AT 명령은 \r\n 으로 끝나야 함
      }
    }
  }
  while (Serial2.available()) {      // 모듈 응답·+RCV 그대로 출력
    Serial.print((char)Serial2.read());
  }
}
