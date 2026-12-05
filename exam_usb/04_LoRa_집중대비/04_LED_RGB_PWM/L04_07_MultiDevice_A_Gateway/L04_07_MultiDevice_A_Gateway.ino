/*
 * ==================================================================
 * 코드명   : L04_07_MultiDevice_A_Gateway
 * 분류     : [자체] "여러 출력 장치 선택 제어" 범용 게이트웨이 (프레임 @이름#값!)
 * 구현 기능: 게이트웨이(A, 주소 116). 엔드노드(115)의 LED/RGB/PWM/SERVO를 프레임 하나로 선택 제어.
 *            입력 방법: ① 프레임 직접   @PWM#512!
 *                       ② "이름 값" 띄어쓰기 → 자동 프레임  PWM 512 → @PWM#512!
 *                       ③ Color Picker 포맷 rgba(255, 0, 128, 1) → 그대로 전송 (B가 RGB로 처리)
 *            명령 목록(B 쪽 처리):
 *              LED ON / LED OFF        → @LED#ON!   온보드 LED
 *              RGB RED (GREEN BLUE WHITE OFF 0~4)   → @RGB#RED!
 *              RGB 255,0,128           → @RGB#255,0,128!  (PWM 혼합)
 *              PWM 0~1023              → @PWM#512!  외부 LED 밝기
 *              SERVO 0~180             → @SERVO#90!
 *              ALL OFF                 → @ALL#OFF!  전부 끄기
 *              GET STATUS              → @GET#STATUS!  → 응답 @STATUS#...!
 *            응답 @ACK#이름=값! / @ERR#이유! 해석, 3초 무응답 시 1회 재전송.
 * 장/주차  : 14장 LoRa + 4·7장 출력 + 12·13장 프레임 / 13주·14주
 * 출처     : LORA_PROTOCOL.md §3·§4, survey/TASKS.md 13.png(프레임 표), 14.png,
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: L04_07_MultiDevice_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치      | NodeMCU 핀   |
 *            | LoRa TXD  | D6 (GPIO12)  |
 *            | LoRa RXD  | D5 (GPIO14)  |
 *            | LoRa VDD  | 3V3          |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LED ON / RGB BLUE / RGB 255,0,128 / PWM 300 / SERVO 45 / GET STATUS / @SERVO#999!
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > PWM 300                               [수신] @PWM#300! (보낸 주소 116, RSSI -40)
 *   [송신] @PWM#300!                        PWM LED = 300
 *   [수신] @ACK#PWM=300! (RSSI -39)         [송신] @ACK#PWM=300!
 *   결과: 성공 → PWM=300
 *   > GET STATUS                            [수신] @GET#STATUS! …
 *   [송신] @GET#STATUS!                     [송신] @STATUS#LED=OFF,RGB=0/0/0,PWM=300,SERVO=90!
 *   [수신] @STATUS#LED=OFF,RGB=0/0/0,PWM=300,SERVO=90! (RSSI -39)
 *   STATUS : LED=OFF,RGB=0/0/0,PWM=300,SERVO=90
 *   > @SERVO#999!                           [수신] @SERVO#999! … 범위 오류
 *   [송신] @SERVO#999!                      [송신] @ERR#RANGE!
 *   [수신] @ERR#RANGE! (RSSI -39)
 *   결과: 오류 → RANGE
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 프레임 문자
 * 원본 대비: 원본 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // 응답 대기 시간(ms)
const String FRAME_START = "@";   // B 와 같아야 함
const String FRAME_SEP   = "#";
const String FRAME_END   = "!";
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
  Serial.println("=== 여러 출력 장치 선택 제어 (A 게이트웨이) ===");
  Serial.println("LED ON|OFF   RGB RED|GREEN|BLUE|WHITE|OFF|0~4   RGB r,g,b");
  Serial.println("PWM 0~1023   SERVO 0~180   ALL OFF   GET STATUS");
  Serial.println("(프레임 직접 입력도 가능: @PWM#512!)");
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

// B 응답 해석
void processRx(String rx) {
  waitingAck = false;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (rx.startsWith("@") && rx.endsWith("!") && rx.indexOf('#') > 0) {
    int sep = rx.indexOf('#');
    String name = rx.substring(1, sep);
    String value = rx.substring(sep + 1, rx.length() - 1);
    if (name == "ACK")      Serial.println("결과: 성공 → " + value);
    else if (name == "ERR") Serial.println("결과: 오류 → " + value);
    else                    Serial.println(name + " : " + value);
  }
}

// "PWM 512" → "@PWM#512!" (이미 프레임이거나 띄어쓰기 없으면 그대로)
String makeFrame(String cmd) {
  if (cmd.startsWith(FRAME_START)) return cmd;
  if (cmd.startsWith("rgba(") || cmd.startsWith("RGBA(")) return cmd;  // Color Picker 포맷은 그대로
  int sp = cmd.indexOf(' ');
  if (sp < 0) return cmd;
  String name = cmd.substring(0, sp);
  String value = cmd.substring(sp + 1);
  name.toUpperCase();
  value.trim();
  return FRAME_START + name + FRAME_SEP + value + FRAME_END;
}

void setup() {
  Serial.begin(115200);
  loraSetup();            // LoRa 모듈 설정 (주소 116)
  printHelp();
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      sendCommand(makeFrame(cmd));
    }
  }
  checkTimeout();
}
