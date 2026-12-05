/*
 * ==================================================================
 * 코드명   : L02_02_TypeDetect_B_EndNode
 * 분류     : [자체] 응용
 * 구현 기능: 정수/실수/문자열 전송 테스트의 B측
 *            - 받은 문자열의 자료형 판별 (부호 +/-, 숫자, 소수점 1개)
 *              정수   → @INT#값x2!      예) 12   → @INT#24!
 *              실수   → @FLOAT#값x2!    예) -3.5 → @FLOAT#-7.00!
 *              문자열 → @TEXT#길이!     예) hello → @TEXT#5!
 *            짝: L02_02_TypeDetect_A_Gateway
 * 장/주차  : 14장 LoRa / 13주 (1장 String toInt/toFloat 응용)
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (A 보드에서) 12 / -3.5 / hello / 1.2.3(→문자열) / +7(→정수)
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > 1.2.3                                [수신] 1.2.3 (from 116, RSSI -40)
 *   [송신] 1.2.3                           [판별] 문자열(TEXT) "1.2.3" → 길이 5
 *   [응답] @TEXT#5!                        [송신] @TEXT#5!
 *     → B 판별: 문자열, 길이 = 5
 *   > +7                                   [수신] +7 (from 116, RSSI -40)
 *   [송신] +7                              [판별] 정수(INT) 7 → x2 = 14
 *   [응답] @INT#14!                        [송신] @INT#14!
 * 주의     : 정수는 long 범위(약 ±21억)까지. 그보다 크면 toInt() 값이 틀어짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, MULTIPLIER / [시험 수정 구간: 명령 처리] → 응답 형식
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청=평문 값, 응답=@INT#n! / @FLOAT#x! / @TEXT#len!, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
#define MULTIPLIER   2       // 숫자에 곱할 값 (문제에서 "3배"면 3)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 모든 LoRa 스케치 동일) =====
#include <SoftwareSerial.h>          // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                     // D6(GPIO12) ← LoRa TXD
#define TxPin 14                     // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);  // LoRa 모듈용 소프트웨어 시리얼 객체
#define DEBUG true                   // true: AT 응답(+OK 등)을 시리얼 모니터에 출력
String rcvString = "";               // LoRa 모듈에서 받은 한 줄
int rxAddress = 0;                   // 마지막으로 받은 메시지의 보낸 쪽 주소
int rxRSSI = 0;                      // 마지막 수신 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;                       // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";              // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);            // LoRa 모듈에 커맨드 전송
  long int time = millis();          // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {    // 수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read();       // 버퍼에서 1바이트 읽어오기
      response += c;                 // 응답 문자열 만들기
    }
  }
  if (debug) {                       // 디버그가 참이면
    Serial.print(response);          // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;                   // 응답 문자열 반환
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

// 자료형 판별: "INT", "FLOAT", "TEXT" 중 하나 반환
String detectType(String s) {
  if (s.length() == 0) return "TEXT";
  int start = 0;
  if (s.charAt(0) == '+' || s.charAt(0) == '-') start = 1;   // 부호 허용
  if (start >= (int)s.length()) return "TEXT";                // "+" 혼자면 문자열
  int digits = 0, dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (isDigit(c)) digits++;
    else if (c == '.') dots++;
    else return "TEXT";                                       // 숫자/점 외 문자 → 문자열
  }
  if (digits == 0) return "TEXT";                             // "." 혼자 등
  if (dots == 0) return "INT";
  if (dots == 1) return "FLOAT";
  return "TEXT";                                              // 점 2개 이상
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 115)
  Serial.println("B(115) 값 대기 중...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");

  // ===== [시험 수정 구간: 명령 처리] =====
  String type = detectType(rx);
  String reply;
  if (type == "INT") {
    long v = rx.toInt();
    long r = v * MULTIPLIER;
    Serial.println("[판별] 정수(INT) " + String(v) + " → x" + String(MULTIPLIER) + " = " + String(r));
    reply = "@INT#" + String(r) + "!";
  } else if (type == "FLOAT") {
    float v = rx.toFloat();
    float r = v * MULTIPLIER;
    Serial.println("[판별] 실수(FLOAT) " + String(v, 2) + " → x" + String(MULTIPLIER) + " = " + String(r, 2));
    reply = "@FLOAT#" + String(r, 2) + "!";
  } else {
    Serial.println("[판별] 문자열(TEXT) \"" + rx + "\" → 길이 " + String(rx.length()));
    reply = "@TEXT#" + String(rx.length()) + "!";
  }
  // ===== [명령 처리 끝] =====

  loraSend(PEER_ADDRESS, reply);
}
