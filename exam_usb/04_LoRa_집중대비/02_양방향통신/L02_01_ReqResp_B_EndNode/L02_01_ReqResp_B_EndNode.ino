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
 * ==================================================
 * [시험 문제에서 이 코드를 선택하는 상황]
 * - B 보드가 명령을 받아 처리 후 @CMD#VAL! 형식으로 회신하는 엔드노드 역할
 * - 명령 목록이 주어지면 makeReply() 안에 if 블록을 추가하면 됨
 *
 * [시험 조건별 수정 방법]
 * 1. 주소 변경: MY_ADDRESS(115) / PEER_ADDRESS(116) 수정
 * 2. 명령 추가 (가장 자주 수정): [시험 수정 구간: 명령 처리] 의 makeReply() 에 if 블록 추가
 *    예) if (cmd == "TEMP") { return "@TEMP#" + String(temp, 1) + "!"; }
 * 3. DHT22 명령 추가 시:
 *    - 상단에 #include "DHT.h" 및 DHT dht(D7, DHT22); 추가
 *    - setup()에 dht.begin(); 추가
 *    - makeReply()에 DHT 측정 블록 추가 (2초 간격 주의: millis() 체크 or 직전값 재사용)
 * 4. LED 명령 추가 시:
 *    - 전역에 pinMode(LED_BUILTIN, OUTPUT); 등 선언
 *    - makeReply()에 digitalWrite() 블록 추가
 * 5. 응답 프레임 변경("@CMD#VAL!" → 다른 형식):
 *    return 문의 "@" + cmd + "#" + val + "!" 부분 수정
 *    [연동 수정] A 쪽 sep 파싱(rx.startsWith("@") 등)도 함께 수정
 *
 * [건드리지 않아도 되는 부분]
 * - sendData(), loraSetup(), loraReceive(), loraSend() 함수 내부
 * - loop()의 loraReceive() → makeReply() → loraSend() 흐름
 *
 * [관련 코드]
 * - L02_01_ReqResp_A_Gateway.ino — A 측 명령 입력 및 응답 해석
 * ==================================================
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // [수정] 이 보드(B/엔드노드) 주소.
                             // [연동 수정] A의 PEER_ADDRESS와 반드시 일치해야 함.
#define PEER_ADDRESS 116     // [수정] 상대(A/게이트웨이) 주소.
                             // [연동 수정] A의 MY_ADDRESS와 반드시 일치해야 함.
                             // [주의] loraSend()에서 고정 PEER_ADDRESS로 보냄.
                             //        A가 여러 보드 중 하나이면 loraSend(rxAddress, reply)로 변경 가능.
#define NETWORK_ID   6       // [수정] 두 보드 동일. 과제 지정 값으로 변경.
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
// [수정] 시험에서 요구하는 명령에 따라 아래 if 블록을 추가/수정.
//        명령 이름이 다르면 cmd == "UP" 의 "UP" 부분만 바꾸면 됨.
String makeReply(String req) {
  int sp = req.indexOf(' ');                          // 첫 공백 = 명령/인자 구분
  String cmd = (sp < 0) ? req : req.substring(0, sp);
  String arg = (sp < 0) ? "" : req.substring(sp + 1);
  cmd.toUpperCase();                                  // 대소문자 구분 없이

  if (cmd == "UP") {                                  // [수정] 명령어 "UP" → 필요 시 변경
    arg.toUpperCase();
    return "@UP#" + arg + "!";
  }
  if (cmd == "LEN") {                                 // [수정] 명령어 "LEN" → 필요 시 변경
    return "@LEN#" + String(arg.length()) + "!";
  }
  if (cmd == "REV") {                                 // [수정] 명령어 "REV" → 필요 시 변경
    String r = "";
    for (int i = arg.length() - 1; i >= 0; i--) r += arg[i];
    return "@REV#" + r + "!";
  }
  if (cmd == "PING") {                                // [수정] 명령어 "PING" → 필요 시 변경
    return "@PONG#" + String(millis() / 1000) + "!";
  }
  // [추가] 새 명령 추가 시 여기에 if 블록 삽입:
  //   if (cmd == "ADD") { return "@ADD#" + String(a + b) + "!"; }
  return "@ECHO#" + req + "!";                        // [유지 권장] 알 수 없는 명령: 그대로 되돌림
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
    // [수정] 고정 PEER_ADDRESS로 보내는 경우: loraSend(PEER_ADDRESS, reply)
    //        보낸 쪽에게 그대로 돌려줄 경우: loraSend(rxAddress, reply)
    loraSend(PEER_ADDRESS, reply);
    // [추가] 수신 후 LED/LCD 반응이 필요하면 여기에 추가
  }
}
