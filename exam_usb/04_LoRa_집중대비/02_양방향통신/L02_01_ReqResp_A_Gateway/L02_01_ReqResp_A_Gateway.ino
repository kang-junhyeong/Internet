/*
 * ==================================================================
 * 코드명   : L02_01_ReqResp_A_Gateway
 * 분류     : [자체] 응용 — 교재 실험 14-3(게이트웨이 명령 → 엔드노드 응답) 구조 확장
 * 구현 기능: 요청/응답(Request/Response)의 A측
 *            - 시리얼 모니터에 입력한 명령을 B(115)로 송신
 *            - B의 응답(@ECHO#...!, @UP#...! 등)을 받아 출력 + 걸린 시간(ms) 표시
 *            - RESP_TIMEOUT(3000ms) 안에 응답 없으면 [타임아웃]
 *            짝: L02_01_ReqResp_B_EndNode
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 자체 제작 (교재 p.436~438 실험 14-3 게이트웨이 구조 참고)
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hello  /  UP hello  /  LEN koreatech  /  REV abc  /  PING
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > hello                                [수신] hello (from 116, RSSI -40)
 *   [송신] hello                           [송신] @ECHO#hello!
 *   [응답] @ECHO#hello! (RSSI -41)
 *     명령=ECHO, 값=hello
 *     응답 시간: 1012 ms
 *   > UP hello                             [수신] UP hello (from 116, RSSI -40)
 *   [송신] UP hello                        [송신] @UP#HELLO!
 *   [응답] @UP#HELLO! (RSSI -40)
 *     명령=UP, 값=HELLO
 *     응답 시간: 1030 ms
 *   (B 꺼져 있으면)  [타임아웃] 3000 ms 안에 응답 없음
 *   ※ 응답 시간에는 loraSend()의 delay(300)과 B측 delay(300)이 포함됨
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, RESP_TIMEOUT
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청=평문 "명령 인자", 응답=@CMD#VAL!
 *            (ECHO/UP/LEN/REV/PONG), NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================
 * [시험 문제에서 이 코드를 선택하는 상황]
 * - A 보드에서 명령 입력 → B 보드가 처리 후 결과를 @CMD#VAL! 형식으로 회신하는 구조
 * - 계산기나 센서 요청/응답과 같이 단방향 요청+단방향 응답 패턴
 *
 * [시험 조건별 수정 방법]
 * 1. 주소 변경: MY_ADDRESS(116) / PEER_ADDRESS(115) 수정
 * 2. 타임아웃 변경: RESP_TIMEOUT 값 수정 (ms 단위)
 * 3. 명령 목록 추가: B 쪽 makeReply() 에만 명령을 추가하면 됨 (A는 그대로)
 * 4. 응답 형식 변경(@→다른 구분자): B의 makeReply() return 형식과
 *    이 파일 loop() 안의 sep 파싱 부분 동시 수정 필요
 *
 * [건드리지 않아도 되는 부분]
 * - sendData(), loraSetup(), loraReceive(), loraSend() 함수 내부
 * - checkTimeout(), sendTime/waiting 로직
 *
 * [관련 코드]
 * - L02_01_ReqResp_B_EndNode.ino — B 측 명령 처리 (makeReply 수정)
 * ==================================================
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // [수정] 이 보드(A/게이트웨이) 주소. 과제 주소 사용 시 변경.
                             // [연동 수정] B의 PEER_ADDRESS와 반드시 일치해야 함.
#define PEER_ADDRESS 115     // [수정] 상대(B/엔드노드) 주소.
                             // [연동 수정] B의 MY_ADDRESS와 반드시 일치해야 함.
#define NETWORK_ID   6       // [수정] 두 보드 동일. 과제 지정 값으로 변경.
const unsigned long RESP_TIMEOUT = 3000;   // [수정] 응답 대기 시간(ms). B가 느리면 늘릴 것.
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

unsigned long sendTime = 0;          // 요청 보낸 시각
bool waiting = false;                // 응답 기다리는 중인지

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("명령 입력: hello / UP hello / LEN abc / REV abc / PING");
}

void loop() {
  // 1) 명령 입력 → B로 송신
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      sendTime = millis();           // 시간 측정 시작 (송신 직전)
      waiting = true;
      loraSend(PEER_ADDRESS, cmd);
    }
  }

  // 2) 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) {
    unsigned long elapsed = millis() - sendTime;
    Serial.println("[응답] " + rx + " (RSSI " + String(rxRSSI) + ")");
    // @CMD#VAL! 형식이면 명령과 값을 나눠 출력
    int sep = rx.indexOf('#');
    if (rx.startsWith("@") && rx.endsWith("!") && sep > 0) {
      // [수정] B의 응답 형식이 다르면(예: "RES=46") 아래 파싱 대신 rx.startsWith("RES=") 로 교체
      Serial.println("  명령=" + rx.substring(1, sep) + ", 값=" + rx.substring(sep + 1, rx.length() - 1));
    }
    // [추가] 응답을 LCD에 표시해야 하면 여기에 lcdShow() 또는 lcd.print() 추가
    if (waiting) {
      Serial.println("  응답 시간: " + String(elapsed) + " ms");
      waiting = false;
    }
  }

  // 3) 타임아웃 검사
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    // [수정] 타임아웃 메시지나 타임아웃 후 동작을 바꾸려면 여기 수정
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음 (B 전원·주소·NETWORKID 확인)");
    waiting = false;
  }
}
