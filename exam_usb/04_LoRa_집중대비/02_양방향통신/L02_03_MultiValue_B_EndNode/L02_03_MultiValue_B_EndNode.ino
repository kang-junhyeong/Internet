/*
 * ==================================================================
 * 코드명   : L02_03_MultiValue_B_EndNode
 * 분류     : [자체] 응용
 * 구현 기능: 여러 값을 구분자로 묶어 보내기의 B측
 *            - 받은 문자열에서 구분자 자동 판별 (DELIMS 중 먼저 발견되는 것: , : ;)
 *            - indexOf/substring으로 항목을 하나씩 잘라 번호·자료형과 함께 출력
 *            - 숫자 항목 합계 계산 → @SUM#합계,개수! 회신
 *            짝: L02_03_MultiValue_A_Gateway
 * 장/주차  : 14장 LoRa / 13주 (1장 indexOf/substring 응용)
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (A 보드에서) 12,3.5,hello  /  12:3.5:hello  /  10;20;30
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > 12:3.5:hello                         [수신] 12:3.5:hello (구분자 ':')
 *   [송신] 12:3.5:hello                      항목 1: 12      (정수)
 *   [응답] @SUM#15.50,3!                     항목 2: 3.5     (실수)
 *     → 숫자 합계 = 15.50 (항목 3개)         항목 3: hello   (문자열)
 *                                            숫자 합계 = 15.50 / 항목 수 = 3
 *                                          [송신] @SUM#15.50,3!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, DELIMS / [시험 수정 구간: 명령 처리] → 항목별 처리
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청="값1<구분자>값2..." (구분자 , : ; 자동),
 *            응답=@SUM#합계,개수!, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
String DELIMS = ",:;";       // 구분자 후보 (앞에 있을수록 우선)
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

// 숫자(정수/실수)인지 검사: 부호 1개, 소수점 1개까지 허용
bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = (s.charAt(0) == '+' || s.charAt(0) == '-') ? 1 : 0;
  int digits = 0, dots = 0;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (isDigit(c)) digits++;
    else if (c == '.') dots++;
    else return false;
  }
  return (digits > 0 && dots <= 1);
}

// 문자열에 들어 있는 첫 번째 구분자 찾기 (없으면 0)
char findDelim(String s) {
  for (int i = 0; i < (int)DELIMS.length(); i++) {
    if (s.indexOf(DELIMS.charAt(i)) >= 0) return DELIMS.charAt(i);
  }
  return 0;
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 115)
  Serial.println("B(115) 다중 값 대기 중...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;

  char delim = findDelim(rx);
  if (delim == 0) Serial.println("[수신] " + rx + " (구분자 없음 → 항목 1개)");
  else            Serial.println("[수신] " + rx + " (구분자 '" + String(delim) + "')");

  // ===== [시험 수정 구간: 명령 처리] =====
  float sum = 0;                     // 숫자 합계
  int count = 0;                     // 항목 수
  int start = 0;                     // 현재 항목 시작 위치
  while (true) {
    int pos = (delim == 0) ? -1 : rx.indexOf(delim, start);    // 다음 구분자 위치
    String item = (pos < 0) ? rx.substring(start) : rx.substring(start, pos);
    item.trim();
    count++;
    String kind;
    if (isNumber(item)) {
      kind = (item.indexOf('.') >= 0) ? "실수" : "정수";
      sum += item.toFloat();
    } else {
      kind = "문자열";
    }
    Serial.println("  항목 " + String(count) + ": " + item + "\t(" + kind + ")");
    if (pos < 0) break;              // 마지막 항목
    start = pos + 1;
  }
  Serial.println("  숫자 합계 = " + String(sum, 2) + " / 항목 수 = " + String(count));
  // ===== [명령 처리 끝] =====

  loraSend(PEER_ADDRESS, "@SUM#" + String(sum, 2) + "," + String(count) + "!");
}
