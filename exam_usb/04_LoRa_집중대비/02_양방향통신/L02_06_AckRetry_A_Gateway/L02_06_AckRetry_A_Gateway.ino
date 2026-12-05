/*
 * ==================================================================
 * 코드명   : L02_06_AckRetry_A_Gateway
 * 분류     : [자체] 응용 — LORA_PROTOCOL.md §4 "ACK 방식" 구현
 * 구현 기능: 확인 응답(ACK) + 타임아웃 + 1회 재전송의 A측
 *            - 입력한 문장을 순번 n을 붙여 "@MSG#n:문장!" 으로 송신
 *            - B가 "@ACK#n!" 회신 → [ACK 수신] + 왕복 시간 출력
 *            - ACK_TIMEOUT(3000ms) 안에 ACK 없으면 [타임아웃] → 같은 n으로 1회 재전송
 *            - 재전송 후에도 없으면 [전송 실패]
 *            짝: L02_06_AckRetry_B_EndNode (B의 TEST_DROP_EVERY로 일부러 ACK 빠뜨려 재전송 시연 가능)
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hello  /  LED ON  /  안녕
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > hello                                [메시지 #1] hello (RSSI -40)
 *   [송신] @MSG#1:hello!                   [송신] @ACK#1!
 *   [ACK 수신] #1 확인 (1015 ms, RSSI -41)
 *
 *   (B 전원 끈 상태 / 또는 B의 TEST_DROP_EVERY=2 로 #2 첫 수신 무시)
 *   > world                                [테스트] #2 일부러 ACK 안 보냄
 *   [송신] @MSG#2:world!
 *   [타임아웃] 3000 ms 안에 ACK #2 없음
 *   [재전송 1회] #2                        [메시지 #2] world (RSSI -40)
 *   [송신] @MSG#2:world!                   [송신] @ACK#2!
 *   [ACK 수신] #2 확인 (1010 ms, RSSI -40)
 *   (재전송도 실패하면) [전송 실패] #2 — 재전송 후에도 ACK 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, ACK_TIMEOUT, MAX_RETRY, FRAME 문자
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청 @MSG#n:문장!, 응답 @ACK#n! (형식 오류 시 @ERR#FRAME!),
 *            프레임 '@' '#' '!', NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'     // 프레임 문자 (B와 같게)
#define FRAME_SEP    '#'
#define FRAME_END    '!'
const unsigned long ACK_TIMEOUT = 3000;    // ACK 대기 시간 (ms)
const int MAX_RETRY = 1;                   // 재전송 횟수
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

int seq = 0;                         // 메시지 순번

// 명령과 값으로 프레임 만들기
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 순번 n 메시지를 보내고 ACK를 기다림. 성공 true / 실패 false
bool sendWithAck(int n, String text) {
  String msg = makeFrame("MSG", String(n) + ":" + text);    // @MSG#n:text!
  String ack = makeFrame("ACK", String(n));                 // 기다릴 응답 @ACK#n!

  for (int attempt = 0; attempt <= MAX_RETRY; attempt++) {
    if (attempt > 0) Serial.println("[재전송 " + String(attempt) + "회] #" + String(n));
    unsigned long t0 = millis();
    loraSend(PEER_ADDRESS, msg);

    while (millis() - t0 < ACK_TIMEOUT) {                   // ACK 대기
      String rx = loraReceive();
      if (rx == ack) {
        Serial.println("[ACK 수신] #" + String(n) + " 확인 (" + String(millis() - t0) +
                       " ms, RSSI " + String(rxRSSI) + ")");
        return true;
      } else if (rx.length() > 0) {
        Serial.println("[기타 수신] " + rx);               // 이전 ACK, @ERR#FRAME! 등
      }
      delay(1);                                             // 와치독 리셋 방지 (3초 루프)
    }
    Serial.println("[타임아웃] " + String(ACK_TIMEOUT) + " ms 안에 ACK #" + String(n) + " 없음");
  }
  Serial.println("[전송 실패] #" + String(n) + " — 재전송 후에도 ACK 없음");
  return false;
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("보낼 문장 입력 → @MSG#순번:문장! 으로 송신, ACK 대기 " + String(ACK_TIMEOUT) + " ms");
}

void loop() {
  if (Serial.available()) {
    String text = Serial.readStringUntil('\n');
    text.trim();
    if (text.length() > 0) {
      Serial.println("> " + text);
      seq++;
      sendWithAck(seq, text);
    }
  }

  // 대기 중이 아닐 때 온 메시지 표시 (늦게 도착한 ACK 등)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
