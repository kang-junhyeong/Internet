/*
 * ==================================================================
 * 코드명   : L02_01_ReqResp_B_EndNode
 * 분류     : [자체] 응용 — 교재 실험 14-3(엔드노드: 명령 받아 처리 후 회신) 구조 확장
 * 구현 기능: 요청/응답(Request/Response)의 B측
 *            - A(116)가 보낸 문자열을 받아 처리하고 @CMD#VAL! 형식으로 회신
 *              UP 문장   → @UP#대문자!        LEN 문장 → @LEN#글자수!
 *              REV 문장  → @REV#거꾸로!       PING     → @PONG#가동시간초!
 *              그 외     → @ECHO#받은문장!    (그대로 되돌려 줌)
 *            짝: L02_01_ReqResp_A_Gateway
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.433~435 실험 14-3 엔드 노드 구조 참고)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: (A 보드에서) hello / UP hello / LEN koreatech / REV abc / PING
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > LEN koreatech                        [수신] LEN koreatech (from 116, RSSI -40)
 *   [송신] LEN koreatech                   [송신] @LEN#9!
 *   [응답] @LEN#9! (RSSI -41)
 *     명령=LEN, 값=9
 *     응답 시간: 1005 ms
 *   > REV abc                              [수신] REV abc (from 116, RSSI -40)
 *   [송신] REV abc                         [송신] @REV#cba!
 *   [응답] @REV#cba! (RSSI -40)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소 / [시험 수정 구간: 명령 처리] → makeReply() 에 명령 추가
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청=평문 "명령 인자", 응답=@CMD#VAL!
 *            (ECHO/UP/LEN/REV/PONG), NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이)
#define NETWORK_ID   6       // 두 보드 동일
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

// ===== [시험 수정 구간: 명령 처리] =====
// 받은 요청 문자열 → 회신할 문자열 만들기
String makeReply(String req) {
  int sp = req.indexOf(' ');                          // 첫 공백 = 명령/인자 구분
  String cmd = (sp < 0) ? req : req.substring(0, sp);
  String arg = (sp < 0) ? "" : req.substring(sp + 1);
  cmd.toUpperCase();                                  // 대소문자 구분 없이

  if (cmd == "UP") {                                  // 대문자로
    arg.toUpperCase();
    return "@UP#" + arg + "!";
  }
  if (cmd == "LEN") {                                 // 글자 수 (바이트 수)
    return "@LEN#" + String(arg.length()) + "!";
  }
  if (cmd == "REV") {                                 // 거꾸로 (영문/숫자만 정상)
    String r = "";
    for (int i = arg.length() - 1; i >= 0; i--) r += arg[i];
    return "@REV#" + r + "!";
  }
  if (cmd == "PING") {                                // 가동 시간(초)
    return "@PONG#" + String(millis() / 1000) + "!";
  }
  return "@ECHO#" + req + "!";                        // 그 외: 그대로 되돌림
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 115)
  Serial.println("B(115) 요청 대기 중...");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    String reply = makeReply(rx);
    loraSend(PEER_ADDRESS, reply);   // 보낸 쪽 누구에게나 답하려면 PEER_ADDRESS 대신 rxAddress
  }
}
