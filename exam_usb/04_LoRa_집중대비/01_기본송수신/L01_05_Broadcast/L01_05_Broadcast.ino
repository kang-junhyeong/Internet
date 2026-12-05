/*
 * ==================================================================
 * 코드명   : L01_05_Broadcast
 * 분류     : [자체] 보충
 * 구현 기능: 브로드캐스트(주소 0) 송신 + 지정 주소 송신을 고를 수 있는 채팅
 *            - 그냥 입력      → AT+SEND=0,...  (같은 NETWORKID의 모든 모듈이 받음)
 *            - "@115 문장"    → 115에게만 송신 (주소 지정)
 *            - 받은 메시지는 보낸 주소·RSSI와 함께 출력
 *            모든 보드에 같은 코드, MY_ADDRESS 만 다르게 (116, 115, 117 ...)
 * 근거     : survey/CH14_LoRa.md §8 AT 명령표 11번 — AT+SEND "수신 주소 0~65535(0이면 모든 주소로 전송)"
 *            (강의 p.14~23 / 교재 p.413~417). 실제 동작은 하드웨어에서 확인 필요.
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 2개 이상, RYLR896 2개 이상
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 모두 안녕   /   @115 B만 보세요
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > 모두 안녕                            [전체 수신 ← 116] 모두 안녕 (RSSI -40)
 *   → 주소 0 (브로드캐스트)
 *   [송신] *모두 안녕                      (* = 브로드캐스트 표시 BC_TAG)
 *   > @115 B만 보세요                      [수신 ← 116] B만 보세요 (RSSI -40)
 *   → 주소 115
 *   [송신] B만 보세요
 *   ※ 받는 쪽 +RCV에는 "보낸 쪽 주소"(116)가 찍힘 — 브로드캐스트였는지는 +RCV로 구별 불가
 *     → 이 스케치는 브로드캐스트 메시지 앞에 BC_TAG("*")를 붙여 구별함
 * 주의     : (1) BAND·PARAMETER·NETWORKID가 같은 모듈만 받음 (NETWORKID 다르면 주소 0이어도 못 받음)
 *            (2) 브로드캐스트는 누가 받았는지 알 수 없음 → ACK가 필요하면 주소 지정 송신 사용
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → MY_ADDRESS (보드마다 다르게), BROADCAST_ADDR, BC_TAG
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — 같은 코드, 주소만 다르게(116/115), 브로드캐스트 표시 "*"로 시작, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS     116   // 내 LoRa 주소 (보드마다 다르게: 116, 115, 117 ...)
#define PEER_ADDRESS   115   // (참고용) 기본 상대 주소
#define NETWORK_ID     6     // 모든 보드 동일
#define BROADCAST_ADDR 0     // AT+SEND 수신 주소 0 = 모든 주소
String BC_TAG = "*";         // 브로드캐스트 메시지 앞에 붙이는 표시 (받는 쪽 구별용)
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
  loraSetup();                       // LoRa 설정
  Serial.println("=== 브로드캐스트 채팅 (내 주소 " + String(MY_ADDRESS) + ") ===");
  Serial.println("그냥 입력 → 전체(주소 0) / @주소 문장 → 그 주소에게만");
}

void loop() {
  // 받은 메시지 출력
  String rx = loraReceive();
  if (rx.length() > 0) {
    if (rx.startsWith(BC_TAG)) {
      Serial.println("[전체 수신 ← " + String(rxAddress) + "] " + rx.substring(BC_TAG.length()) +
                     " (RSSI " + String(rxRSSI) + ")");
    } else {
      Serial.println("[수신 ← " + String(rxAddress) + "] " + rx + " (RSSI " + String(rxRSSI) + ")");
    }
  }

  // 입력 처리
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    Serial.println("> " + line);

    if (line.startsWith("@")) {                        // "@115 문장" → 주소 지정
      int sp = line.indexOf(' ');
      if (sp < 0) {
        Serial.println("형식: @주소 문장   (예: @115 hello)");
        return;
      }
      int addr = line.substring(1, sp).toInt();
      String msg = line.substring(sp + 1);
      msg.trim();
      Serial.println("→ 주소 " + String(addr));
      loraSend(addr, msg);
    } else {                                           // 그냥 입력 → 브로드캐스트
      Serial.println("→ 주소 " + String(BROADCAST_ADDR) + " (브로드캐스트)");
      loraSend(BROADCAST_ADDR, BC_TAG + line);
    }
  }
}
