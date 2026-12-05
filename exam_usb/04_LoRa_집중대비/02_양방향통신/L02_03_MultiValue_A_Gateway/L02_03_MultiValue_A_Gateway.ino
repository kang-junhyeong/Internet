/*
 * ==================================================================
 * 코드명   : L02_03_MultiValue_A_Gateway
 * 분류     : [자체] 응용
 * 구현 기능: 여러 값을 구분자로 묶어 보내기의 A측
 *            - "12,3.5,hello" 또는 "12:3.5:hello" 처럼 입력 → 그대로 B(115)로 송신
 *            - AUTO_DEMO true면 INTERVAL마다 "카운터,가동시간,ok" 자동 송신 (입력 없이 시연)
 *            - B가 나눠서 출력하고 숫자 합계를 @SUM#합계,개수! 로 회신 → 출력
 *            ※ 데이터에 콤마가 있어도 공통 loraReceive()는 길이 필드로 잘라 안전
 *              (교수님 원본 3콤마 파싱이면 "12" 까지만 잘림!)
 *            짝: L02_03_MultiValue_B_EndNode
 * 장/주차  : 14장 LoRa / 13주 (1장 indexOf/substring 응용)
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 12,3.5,hello  /  12:3.5:hello  /  1;2;3
 * 예상 출력:
 *   [A 모니터 (116)]                       [B 모니터 (115)]
 *   > 12,3.5,hello                         [수신] 12,3.5,hello (구분자 ',')
 *   [송신] 12,3.5,hello                      항목 1: 12      (정수)
 *   [응답] @SUM#15.50,3!                     항목 2: 3.5     (실수)
 *     → 숫자 합계 = 15.50 (항목 3개)         항목 3: hello   (문자열)
 *                                            숫자 합계 = 15.50 / 항목 수 = 3
 *                                          [송신] @SUM#15.50,3!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] → 주소, AUTO_DEMO, INTERVAL, RESP_TIMEOUT
 * 원본 대비: 자체 제작
 * A/B 대조 : A/B 프로토콜 대조 완료 — A 116 ↔ B 115, 요청="값1<구분자>값2..." (구분자 , : ; 자동),
 *            응답=@SUM#합계,개수!, NETWORKID 6
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일
#define AUTO_DEMO    false   // true: 주기적으로 예시 데이터 자동 송신
const unsigned long INTERVAL = 5000;       // 자동 송신 주기 (ms)
const unsigned long RESP_TIMEOUT = 3000;   // 응답 대기 시간 (ms)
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
unsigned long lastTime = 0;          // 자동 송신 시각
bool waiting = false;                // 응답 기다리는 중인지
int demoCount = 0;                   // 자동 송신 카운터

// 송신하고 응답 대기 시작
void sendRequest(String data) {
  sendTime = millis();
  waiting = true;
  loraSend(PEER_ADDRESS, data);
}

void setup() {
  Serial.begin(115200);              // 시리얼 모니터 통신속도
  delay(500);
  Serial.println();
  loraSetup();                       // LoRa 설정 (주소 116)
  Serial.println("예) 12,3.5,hello  또는  12:3.5:hello  입력");
}

void loop() {
  // 1) 입력 → 송신
  if (Serial.available()) {
    String data = Serial.readStringUntil('\n');
    data.trim();
    if (data.length() > 0) {
      Serial.println("> " + data);
      sendRequest(data);
    }
  }

  // 2) 자동 시연: "카운터,가동시간(초),ok"
  if (AUTO_DEMO && !waiting && millis() - lastTime > INTERVAL) {
    lastTime = millis();
    demoCount++;
    sendRequest(String(demoCount) + "," + String(millis() / 1000.0, 1) + ",ok");
  }

  // 3) 응답: @SUM#합계,개수!
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (rx.startsWith("@SUM#") && rx.endsWith("!")) {
      String body = rx.substring(5, rx.length() - 1);   // "15.50,3"
      int comma = body.indexOf(',');
      if (comma > 0) {
        Serial.println("  → 숫자 합계 = " + body.substring(0, comma) + " (항목 " + body.substring(comma + 1) + "개)");
      }
    }
  }

  // 4) 타임아웃
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}
