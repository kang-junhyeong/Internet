/*
 * ==================================================================
 * 코드명   : L01_03_OneWayAtoB_A_Gateway
 * 분류     : [자체] 보충 — 교재 실험 14-2(주기 송신) 구조를 A→B 방향으로 응용
 * 구현 기능: A(116) → B(115) 단방향 송신
 *            (1) AUTO_SEND true면 INTERVAL(2초)마다 "Welcome to Koreatech n!" 송신 (n 1씩 증가)
 *            (2) 시리얼 모니터에 입력한 한 줄도 즉시 송신
 *            짝: L01_03_OneWayAtoB_B_EndNode (받아서 출력만)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.425~427 실험 14-2 엔드 노드 송신 루프 참고, 방향만 반대)
 * 준비 부품: NodeMCU 1, RYLR896 1 (짝 보드 1세트 별도)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hello B   (또는 아무것도 입력 안 해도 2초마다 자동 송신)
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   [송신] Welcome to Koreatech 1!         ----------------------------
 *   [송신] Welcome to Koreatech 2!         수신 #1 (보낸 주소 116, RSSI -38, SNR 11)
 *   > hello B                              데이터 : Welcome to Koreatech 1!
 *   [송신] hello B                         ----------------------------
 *                                          ...
 *                                          데이터 : hello B
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, AUTO_SEND, INTERVAL, MSG_PREFIX/MSG_SUFFIX
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 → B 115, 평문(프레임 없음), NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
#define AUTO_SEND    true    // true: 주기 자동 송신 / false: 입력한 줄만 송신
const unsigned long INTERVAL = 2000;          // 자동 송신 주기 (ms) — LoRa는 1초 이상 권장
String MSG_PREFIX = "Welcome to Koreatech ";  // 자동 송신 문자열 앞부분
String MSG_SUFFIX = "!";                      // 자동 송신 문자열 뒷부분 (요구사항 "숫자!")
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

unsigned long lastTime = 0;          // 마지막 자동 송신 시각
int value = 0;                       // 자동 송신 카운터

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("A(116) → B(115) 단방향 송신 시작");
}

void loop() {
  // (1) 주기 자동 송신
  if (AUTO_SEND && millis() - lastTime > INTERVAL) {
    lastTime = millis();
    ++value;
    String message = MSG_PREFIX + String(value) + MSG_SUFFIX;
    loraSend(PEER_ADDRESS, message);
  }

  // (2) 입력한 줄 즉시 송신
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.length() > 0) {
      Serial.println("> " + msg);
      loraSend(PEER_ADDRESS, msg);
    }
  }

  // B는 회신하지 않지만, 혹시 온 메시지가 있으면 표시
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
