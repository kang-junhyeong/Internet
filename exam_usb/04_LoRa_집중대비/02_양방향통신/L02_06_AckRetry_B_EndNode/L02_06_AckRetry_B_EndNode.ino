/*
 * ==================================================================
 * 코드명   : L02_06_AckRetry_B_EndNode
 * 분류     : [자체] 응용 — LORA_PROTOCOL.md §4 "ACK 방식" 구현
 * 구현 기능: 확인 응답(ACK) + 타임아웃 + 1회 재전송의 B측
 *            - "@MSG#n:문장!" 을 받으면 문장 출력 후 "@ACK#n!" 회신
 *            - 같은 n이 다시 오면(재전송) [중복] 표시, 출력은 생략하고 ACK만 다시 보냄
 *            - 형식이 틀리면 "@ERR#FRAME!" 회신
 *            - TEST_DROP_EVERY = k (0이 아니면): n이 k의 배수인 메시지의 "첫 수신"에 일부러 ACK 안 보냄
 *              → A의 [타임아웃] → [재전송] → 성공 과정을 보드 두 개만으로 시연
 *            짝: L02_06_AckRetry_A_Gateway
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (A 보드에서) hello / world
 * 예상 출력: (TEST_DROP_EVERY = 2 일 때)
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > hello                                [메시지 #1] hello (RSSI -40)
 *   [송신] @MSG#1:hello!                   [송신] @ACK#1!
 *   [ACK 수신] #1 확인 (1012 ms, RSSI -41)
 *   > world                                [테스트] #2 일부러 ACK 안 보냄
 *   [송신] @MSG#2:world!
 *   [타임아웃] 3000 ms 안에 ACK #2 없음
 *   [재전송 1회] #2                        [메시지 #2] world (RSSI -40)
 *   [송신] @MSG#2:world!                   [송신] @ACK#2!
 *   [ACK 수신] #2 확인 (1008 ms, RSSI -40)
 *   (ACK가 A에 못 가서 A가 재전송한 경우)   [중복] #2 재전송 수신 — ACK만 다시 보냄
 * 주의     : A를 리셋하면 순번이 1부터 다시 시작 → B도 리셋하는 것이 깔끔함
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, TEST_DROP_EVERY, FRAME 문자 / [시험 수정 구간: 명령 처리] → 받은 문장 처리
 * 원본 대비: 자체 제작
 * 검수 수정: A를 재업로드/리셋하면 순번이 1부터 다시 시작해 직전 #1과 같다고 "[중복]" 처리(명령 미실행)되던 문제 →
 *            같은 순번이라도 마지막 처리 후 DUP_WINDOW(10초)가 지났으면 새 메시지로 처리
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청 @MSG#n:문장!, 응답 @ACK#n! (형식 오류 시 @ERR#FRAME!),
 *            프레임 '@' '#' '!', NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'     // 프레임 문자 (A와 같게)
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define TEST_DROP_EVERY 0    // 0: 정상 / 2: 짝수 번 메시지 첫 수신 때 ACK 생략 (재전송 시연용)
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

int lastSeq = -1;                    // 마지막으로 처리한 순번 (중복 검사)
unsigned long lastSeqTime = 0;       // 마지막 순번을 처리한 시각 (검수 수정)
const unsigned long DUP_WINDOW = 10000;  // 이 시간 안에 같은 순번이 오면 재전송(중복)으로 판단
int droppedSeq = -1;                 // 테스트로 ACK를 생략한 순번

// 명령과 값으로 프레임 만들기
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 115)
  Serial.println("B(115) 메시지 대기 중... (TEST_DROP_EVERY=" + String(TEST_DROP_EVERY) + ")");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;

  // "@MSG#" 로 시작하고 "!" 로 끝나며 ':' 가 있어야 올바른 메시지
  String head = String(FRAME_START) + "MSG" + String(FRAME_SEP);
  int colon = rx.indexOf(':');
  if (!rx.startsWith(head) || rx.charAt(rx.length() - 1) != FRAME_END || colon < 0) {
    Serial.println("[형식 오류] " + rx);
    loraSend(PEER_ADDRESS, makeFrame("ERR", "FRAME"));
    return;
  }
  int n = rx.substring(head.length(), colon).toInt();       // 순번
  String text = rx.substring(colon + 1, rx.length() - 1);   // 문장

  // 재전송 시연: k의 배수 순번은 첫 수신 때 ACK 생략
  if (TEST_DROP_EVERY > 0 && n % TEST_DROP_EVERY == 0 && n != droppedSeq) {
    droppedSeq = n;
    Serial.println("[테스트] #" + String(n) + " 일부러 ACK 안 보냄");
    return;
  }

  if (n == lastSeq && millis() - lastSeqTime < DUP_WINDOW) {   // 재전송은 3~4초 안에 옴
    Serial.println("[중복] #" + String(n) + " 재전송 수신 — ACK만 다시 보냄");
  } else {
    lastSeq = n;
    lastSeqTime = millis();
    // ===== [시험 수정 구간: 명령 처리] =====
    Serial.println("[메시지 #" + String(n) + "] " + text + " (RSSI " + String(rxRSSI) + ")");
    // 예) if (text == "LED ON") digitalWrite(LED_BUILTIN, LOW);
    // ===== [명령 처리 끝] =====
  }
  loraSend(PEER_ADDRESS, makeFrame("ACK", String(n)));
}
