/*
 * ==================================================================
 * 코드명   : L02_07_FullDuplexChat_B_EndNode
 * 분류     : [자체] 응용
 * 구현 기능: "언제든 양쪽에서" 보내는 채팅 (메시지 번호 + RSSI 표시)의 B측
 *            - 입력한 문장을 "번호:문장" 으로 송신 (번호 = 내가 보낸 개수)
 *            - 받은 메시지는 [B→A #번호] 문장 (RSSI, SNR) 으로 출력, 번호가 건너뛰면 [누락] 표시
 *            - /stat 입력 → 보낸 수, 받은 수, 누락 수, 마지막·평균 RSSI 출력
 *            - A 스케치와 코드가 같고 주소/이름만 다름
 *            짝: L02_07_FullDuplexChat_A_Gateway
 *            ※ LoRa는 물리적으로 반이중(한 번에 한쪽만 송신). 두 쪽이 정확히 동시에 보내면
 *              충돌로 하나가 사라질 수 있음 → [누락] 표시로 확인 가능
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 반가워 A  /  /stat
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > 안녕 B                               [A→B #1] 안녕 B  (RSSI -40, SNR 11)
 *   [송신] 1:안녕 B
 *                                          > 반가워 A
 *   [B→A #1] 반가워 A  (RSSI -41, SNR 10)  [송신] 1:반가워 A
 *   > /stat
 *   ---- 통계 (A 116) ----
 *   보낸 메시지: 1 / 받은 메시지: 1 / 누락: 0
 *   마지막 RSSI: -41 dBm / 평균 RSSI: -41 dBm
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, MY_NAME / PEER_NAME
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 메시지 "번호:문장" (양쪽 동일 형식), NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
String MY_NAME   = "B";      // 화면 표시용 내 이름
String PEER_NAME = "A";      // 화면 표시용 상대 이름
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

int txCount = 0;                     // 보낸 메시지 수 (= 다음 번호)
int rxCount = 0;                     // 받은 메시지 수
int lostCount = 0;                   // 번호 건너뛴 개수 합
int lastRxNum = 0;                   // 상대가 보낸 마지막 번호
long rssiSum = 0;                    // 평균 RSSI 계산용 합

// 통계 출력
void printStat() {
  Serial.println("---- 통계 (" + MY_NAME + " " + String(MY_ADDRESS) + ") ----");
  Serial.println("보낸 메시지: " + String(txCount) + " / 받은 메시지: " + String(rxCount) +
                 " / 누락: " + String(lostCount));
  if (rxCount > 0) {
    Serial.println("마지막 RSSI: " + String(rxRSSI) + " dBm / 평균 RSSI: " + String(rssiSum / rxCount) + " dBm");
  }
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정
  Serial.println("=== 양방향 채팅 " + MY_NAME + "(" + String(MY_ADDRESS) + ") ↔ " +
                 PEER_NAME + "(" + String(PEER_ADDRESS) + ") === /stat = 통계");
}

void loop() {
  // 1) 받은 메시지: "번호:문장"
  String rx = loraReceive();
  if (rx.length() > 0) {
    int colon = rx.indexOf(':');
    int num = (colon > 0) ? rx.substring(0, colon).toInt() : 0;
    String text = (colon > 0) ? rx.substring(colon + 1) : rx;
    rxCount++;
    rssiSum += rxRSSI;
    Serial.println("[" + PEER_NAME + "→" + MY_NAME + " #" + String(num) + "] " + text +
                   "  (RSSI " + String(rxRSSI) + ", SNR " + String(rxSNR) + ")");
    if (num < lastRxNum) {                       // 상대가 리셋됨 → 번호 다시 시작
      Serial.println("  (상대 번호 재시작)");
    } else if (num > lastRxNum + 1) {
      lostCount += num - lastRxNum - 1;
      Serial.println("  [누락] " + String(num - lastRxNum - 1) + "개 못 받음");
    }
    lastRxNum = num;
  }

  // 2) 입력: 문장 송신 또는 /stat
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    if (line == "/stat") {
      printStat();
      return;
    }
    Serial.println("> " + line);
    txCount++;
    loraSend(PEER_ADDRESS, String(txCount) + ":" + line);
  }
}
