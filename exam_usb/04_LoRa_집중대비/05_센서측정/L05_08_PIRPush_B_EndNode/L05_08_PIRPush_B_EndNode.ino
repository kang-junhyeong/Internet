/*
 * ==================================================================
 * 코드명   : L05_08_PIRPush_B_EndNode
 * 분류     : [자체] LoRa PIR 상태 푸시 (교재 실험 5-4 에지 검출 응용)
 * 구현 기능: 엔드노드(115). PIR(SEN0171) 출력의 에지를 검출해 변할 때마다 A(116)로 푸시
 *              LOW→HIGH(움직임 감지) → "@PIR#1!"   HIGH→LOW(출력시간 종료) → "@PIR#0!"
 *            A가 "PIR" 요청하면 현재 상태 회신 "@PIR#0!"
 * 장/주차  : 14장 LoRa + 5장 디지털 입력 / 5·14주
 * 출처     : 자체 제작 (근거: original_code/CH05/CH05-04_PIR_Detect_lec.txt, CH05-05_PIR_LED_book.txt,
 *            CH14-05_TxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, PIR 센서(SEN0171) 1 (짝: L05_08_PIRPush_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            PIR VCC-3V3(또는 Vin 5V, 모듈 사양 확인), GND-GND, OUT-D4(GPIO2)
 *            ※ D4는 온보드 LED와 같은 핀 → PIR HIGH일 때 B의 온보드 LED가 꺼짐/켜짐이 같이 바뀜(정상)
 *            ※ 리셋 순간 PIR 출력이 LOW면 부팅 실패 가능 → 업로드/리셋 때 PIR OUT을 잠시 빼거나 PIR_PIN을 D7로
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (손을 PIR 앞에서 움직임)  /  [A 모니터] PIR
 * 예상 출력: [B 모니터] 움직임 감지!!!            [A 모니터] [수신] @PIR#1! (RSSI -40)
 *                       [송신] @PIR#1!                        => 움직임 감지!!! (A 온보드 LED ON, 누적 1회)
 *                       출력시간 종료!!!                      [수신] @PIR#0!
 *                       [송신] @PIR#0!                        => 출력시간 종료 (A 온보드 LED OFF)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, PIR 핀, 워밍업 시간, 명령 이름
 * 원본 대비: 자체 제작 (교재 lastPirStatus/currentPirStatus 에지 검출 구조 그대로 사용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const int motionSensorPin = D4;            // PIR OUT (교재 GPIO2 = D4)
const unsigned long PIR_WARMUP = 3000;     // 전원 투입 후 PIR 안정화 대기(ms) — SEN0171은 수 초 필요
String CMD_PIR = "PIR";                    // 푸시/요청 이름
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}

boolean lastPirStatus = LOW;     // 이전 PIR 상태 (교재 변수명)
boolean currentPirStatus = LOW;  // 현재 PIR 상태

void setup() {
  Serial.begin(115200);
  pinMode(motionSensorPin, INPUT);   // PIR 센서를 입력으로 설정
  loraSetup();
  Serial.println("PIR 안정화 대기 " + String(PIR_WARMUP / 1000) + "초...");
  delay(PIR_WARMUP);
  lastPirStatus = digitalRead(motionSensorPin);
  Serial.println("L05_08 B: PIR 상태 변화 시 A로 푸시");
}

void loop() {
  currentPirStatus = digitalRead(motionSensorPin);           // 현재 PIR 상태 읽음
  if (lastPirStatus == LOW && currentPirStatus == HIGH) {    // 움직임 감지 (LOW to HIGH)
    Serial.println("움직임 감지!!!");
    loraSend(PEER_ADDRESS, makeFrame(CMD_PIR, "1"));
  }
  if (lastPirStatus == HIGH && currentPirStatus == LOW) {    // 출력시간 종료 (HIGH to LOW)
    Serial.println("출력시간 종료!!!");
    loraSend(PEER_ADDRESS, makeFrame(CMD_PIR, "0"));
  }
  lastPirStatus = currentPirStatus;                          // 이전 상태 갱신

  String rx = loraReceive();                                 // A의 상태 요청
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (requestItem(rx) == CMD_PIR) loraSend(PEER_ADDRESS, makeFrame(CMD_PIR, String(currentPirStatus ? 1 : 0)));
    else loraSend(PEER_ADDRESS, makeFrame("ERR", "UNKNOWN"));
  }
}
