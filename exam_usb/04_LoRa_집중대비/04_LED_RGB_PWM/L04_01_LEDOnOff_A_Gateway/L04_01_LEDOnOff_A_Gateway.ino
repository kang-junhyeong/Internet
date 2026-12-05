/*
 * ==================================================================
 * 코드명   : L04_01_LEDOnOff_A_Gateway
 * 분류     : [자체] 교재 실험 14-3 게이트웨이(평문 "LED ON"/"LED OFF") 구조 확장
 * 구현 기능: 게이트웨이(A, 주소 116). 시리얼 모니터에 친 문자열을 그대로 엔드노드(115)로 전송.
 *            엔드노드 응답(@ACK#...! / @ERR#...!)을 해석해 출력. 3초 안에 응답 없으면 1회 재전송.
 *            명령: LED ON / LED OFF (온보드 LED) · LED2 ON / LED2 OFF (외부 LED D7)
 *                  ALL ON / ALL OFF · STATUS (현재 상태 묻기)
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 13주
 * 출처     : original_code/CH14/CH14-06_RxBiDirection_book.txt (게이트웨이 구조),
 *            LORA_PROTOCOL.md §3 공통 코드 블록
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: L04_01_LEDOnOff_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14), NRST·NC 미연결
 *            | 장치      | NodeMCU 핀     |
 *            | LoRa TXD  | D6 (GPIO12)    |
 *            | LoRa RXD  | D5 (GPIO14)    |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (Both NL & CR 도 동작 — trim 처리)
 * 입력 예시: LED ON   /   LED2 ON   /   ALL OFF   /   STATUS
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > LED ON                                [수신] LED ON (보낸 주소 116, RSSI -42)
 *   [송신] LED ON                           온보드 LED 켜기
 *   [수신] @ACK#LED ON! (RSSI -41)          [송신] @ACK#LED ON!
 *   결과: 성공 → LED ON
 *   > LED3 ON                               [수신] LED3 ON (보낸 주소 116, RSSI -42)
 *   [송신] LED3 ON                          알 수 없는 명령
 *   [수신] @ERR#UNKNOWN! (RSSI -41)         [송신] @ERR#UNKNOWN!
 *   결과: 오류 → UNKNOWN
 *   (B 전원이 꺼져 있으면) [타임아웃] 응답 없음 → 1회 재전송 … [실패] 응답 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 내 주소, 상대 주소, NETWORKID, 응답 대기 시간
 * 원본 대비: 원본은 응답을 기다리지 않음 → ACK 해석 + 3초 타임아웃·1회 재전송 추가,
 *            공통 블록 loraReceive()로 수신(데이터에 콤마 있어도 안전)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // 응답 대기 시간(ms) — 넘으면 1회 재전송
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

String lastCmd = "";          // 마지막으로 보낸 명령 (재전송용)
boolean waitingAck = false;   // 응답 기다리는 중인지
unsigned long sendTime = 0;   // 명령을 보낸 시각(millis)
int retryCount = 0;           // 재전송 횟수

// 사용법 출력
void printHelp() {
  Serial.println("=== LED 원격 제어 (A 게이트웨이) ===");
  Serial.println("LED ON / LED OFF   : B 온보드 LED");
  Serial.println("LED2 ON / LED2 OFF : B 외부 LED(D7)");
  Serial.println("ALL ON / ALL OFF / STATUS");
}

// 명령 전송 + 응답 대기 시작
void sendCommand(String cmd) {
  lastCmd = cmd;
  retryCount = 0;
  loraSend(PEER_ADDRESS, cmd);
  waitingAck = true;
  sendTime = millis();
}

// 응답이 ACK_TIMEOUT 안에 안 오면 1회 재전송, 그래도 없으면 실패 출력
void checkTimeout() {
  if (waitingAck && millis() - sendTime > ACK_TIMEOUT) {
    if (retryCount < 1) {
      retryCount++;
      Serial.println("[타임아웃] 응답 없음 → 1회 재전송");
      loraSend(PEER_ADDRESS, lastCmd);
      sendTime = millis();
    } else {
      Serial.println("[실패] 응답 없음 — B 전원/주소/NETWORKID/배선 확인");
      waitingAck = false;
    }
  }
}

// B에서 온 응답 해석: @ACK#값! → 성공, @ERR#값! → 오류, 그 외는 그대로 출력
void processRx(String rx) {
  waitingAck = false;   // 무엇이든 응답이 오면 대기 종료
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("@") && rx.endsWith("!") && rx.indexOf('#') > 0) {
    int sep = rx.indexOf('#');
    String name = rx.substring(1, sep);              // ACK / ERR / STATE
    String value = rx.substring(sep + 1, rx.length() - 1);
    if (name == "ACK")      Serial.println("결과: 성공 → " + value);
    else if (name == "ERR") Serial.println("결과: 오류 → " + value);
    else                    Serial.println(name + " : " + value);
  }
}

void setup() {
  Serial.begin(115200);   // 시리얼 모니터 통신속도
  loraSetup();            // LoRa 모듈 설정 (주소 116)
  printHelp();
}

void loop() {
  // 1) LoRa 수신 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 모니터 입력 → 그대로 B로 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                       // '\r', 공백 제거
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      sendCommand(cmd);
    }
  }

  // 3) 응답 타임아웃 검사
  checkTimeout();
}
