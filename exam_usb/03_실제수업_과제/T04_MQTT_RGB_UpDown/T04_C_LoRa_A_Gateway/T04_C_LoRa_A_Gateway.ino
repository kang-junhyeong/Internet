/*
 * ==================================================================
 * 코드명   : T04_C_LoRa_A_Gateway
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 4주(2)를 MQTT 대신 LoRa로 (A 게이트웨이 = MQTT 앱 역할)
 * 구현 기능: A(주소 116) 시리얼 모니터에 Up / Down 입력 → LoRa로 B(115)에 전송 (Radio Buttons 대체).
 *            B가 회신한 @COLOR#RED! 를 "[Text Log] 빨간색" 으로 출력 (Text Log 판넬 대체).
 *            3초 안에 회신 없으면 [타임아웃] 출력 (Up/Down은 재전송하면 두 칸 이동하므로 자동 재전송 안 함).
 * 장/주차  : 14장 LoRa + 4장 디지털 출력 / 과제 4주(2)
 * 출처     : survey/TASKS.md 4.png, LORA_PROTOCOL.md §3·§4, CH14 sendData() 원본
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: T04_C_LoRa_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: Up / Down / Status
 * 예상 출력:
 *   [A 모니터]                         [B 모니터]
 *   > Up                               [수신] Up (보낸 주소 116, RSSI -40)
 *   [송신] Up                          RGB LED : 빨간색
 *   [수신] @COLOR#RED! (RSSI -41)      [송신] @COLOR#RED!
 *   [Text Log] 빨간색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORKID, 응답 대기 시간
 * 원본 대비: 과제 원문의 MQTT 앱 → 시리얼+LoRa 로 대체 (교수님 원본 코드 없음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const unsigned long ACK_TIMEOUT = 3000;  // 회신 대기 시간(ms)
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

boolean waitingReply = false;  // 회신 기다리는 중인지
unsigned long sendTime = 0;    // 명령 보낸 시각

// 영문 색 코드 → 한글 색 이름 (Text Log 표시용)
String korName(String c) {
  if (c == "OFF")   return "끄기";
  if (c == "RED")   return "빨간색";
  if (c == "GREEN") return "초록색";
  if (c == "BLUE")  return "파란색";
  if (c == "WHITE") return "백색";
  return c;
}

// B 회신 처리: @COLOR#색! → Text Log, @ERR#..! → 오류
void processRx(String rx) {
  waitingReply = false;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  int sep = rx.indexOf('#');
  if (rx.startsWith("@") && rx.endsWith("!") && sep > 0) {
    String name = rx.substring(1, sep);
    String value = rx.substring(sep + 1, rx.length() - 1);
    if (name == "COLOR") Serial.println("[Text Log] " + korName(value));
    else Serial.println(name + " : " + value);
  }
}

void setup() {
  Serial.begin(115200);
  loraSetup(); // LoRa 모듈 설정 (주소 116)
  Serial.println("=== 과제 4주 LoRa판 A: Up / Down / Status 입력 ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      loraSend(PEER_ADDRESS, cmd); // 입력 그대로 전송 (B가 대소문자 무시)
      waitingReply = true;
      sendTime = millis();
    }
  }

  if (waitingReply && millis() - sendTime > ACK_TIMEOUT) {
    waitingReply = false;
    Serial.println("[타임아웃] 회신 없음 — B 전원/주소/NETWORKID/배선 확인");
  }
}
