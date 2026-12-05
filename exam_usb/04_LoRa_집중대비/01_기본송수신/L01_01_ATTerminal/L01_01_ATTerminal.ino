/*
 * ==================================================================
 * 코드명   : L01_01_ATTerminal
 * 분류     : [자체] 보충 — 교재 실험 14-1(ESP8266_RYLR_ATcommand) 확장
 * 구현 기능: 시리얼 모니터 ↔ LoRa 모듈 중계(터미널)
 *            - "AT"로 시작하는 줄 → 모듈로 그대로 전달 (끝에 \r\n 자동 추가)
 *            - 그 외 문자열 → 자동으로 AT+SEND=PEER_ADDRESS,길이,문자열 로 감싸 전송 (AUTO_WRAP)
 *            - 모듈 출력(+OK, +RCV=...)은 그대로 화면에 출력
 *            - AUTO_CONFIG true면 시작할 때 교수님 순서로 자동 설정 (14-1은 손으로 설정)
 *            → 두 보드에 올리고 창 2개 열면 코드 수정 없이 "보드끼리 대화" 가능
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 교재 p.421~422 실험 14-1, original_code/CH14/CH14-02_ATcommand_book.txt 구조 확장
 * 준비 부품: NodeMCU 1, RYLR896 1 (대화하려면 2세트)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR" (trim 후 \r\n 붙이므로 둘 다 동작)
 * 입력 예시: AT+ADDRESS?   /  AT+SEND=115,5,HELLO  /  HELLO (자동 감싸기)
 * 예상 출력: (A=116 에서 HELLO 입력, B=115 도 같은 스케치)
 *   [A 모니터] > HELLO                      [B 모니터] +RCV=116,5,HELLO,-38,11
 *              > AT+SEND=115,5,HELLO
 *              +OK
 *   [A 모니터] > AT+ADDRESS?
 *              +ADDRESS=116
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → MY_ADDRESS / PEER_ADDRESS (B 보드는 115 / 116으로 맞바꿈), AUTO_CONFIG, AUTO_WRAP
 * 원본 대비: 원본은 바이트 단위 중계(줄끝 "Both NL & CR" 필수) → 줄 단위로 읽고 trim + "\r\n" 추가,
 *            자동 설정·자동 AT+SEND 감싸기 추가
 * A/B 대조 : A/B 프로토콜 대조 완료 — 같은 스케치, A(116→115) / B(115→116), NETWORKID 6 동일
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A 보드 116 / B 보드 115)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (A 보드 115 / B 보드 116)
#define NETWORK_ID   6       // 두 보드 동일
#define AUTO_CONFIG  true    // true: 시작 시 자동 설정 / false: 교재 14-1처럼 손으로 AT 명령 입력
#define AUTO_WRAP    true    // true: AT로 시작하지 않는 줄은 AT+SEND로 감싸 상대에게 전송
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

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  if (AUTO_CONFIG) {
    loraSetup();                     // 교수님 순서로 자동 설정
  } else {
    Serial2.begin(115200);           // LoRa 모듈 기본 속도 115200
    Serial.println("수동 설정 모드: AT, AT+ADDRESS=..., AT+NETWORKID=6 ... 직접 입력");
  }
  Serial.println("내 주소 " + String(MY_ADDRESS) + " → 상대 " + String(PEER_ADDRESS) + " | AT명령 또는 보낼 문자열 입력");
}

void loop() {
  // LoRa 모듈 → 시리얼 모니터 (교수님 원본처럼 1바이트씩 그대로 출력)
  if (Serial2.available() > 0) {
    while (Serial2.available()) {
      char ch = Serial2.read();
      Serial.print(ch);
    }
  }

  // 시리얼 모니터 → LoRa 모듈
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                      // \r, 공백 제거
    if (cmd.length() == 0) return;
    Serial.println("> " + cmd);

    String head = cmd.substring(0, 2);
    head.toUpperCase();
    if (head == "AT" || !AUTO_WRAP) {
      Serial2.print(cmd + "\r\n");   // AT 명령은 반드시 \r\n 으로 끝나야 함 (+ERR=1 방지)
    } else {
      // 일반 문자열 → AT+SEND=상대주소,길이,데이터
      String at = "AT+SEND=" + String(PEER_ADDRESS) + "," + String(cmd.length()) + "," + cmd;
      Serial.println("> " + at);
      Serial2.print(at + "\r\n");
    }
  }
}
