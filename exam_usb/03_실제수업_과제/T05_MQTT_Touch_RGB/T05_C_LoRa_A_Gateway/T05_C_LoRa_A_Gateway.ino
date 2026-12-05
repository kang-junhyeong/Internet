/*
 * ==================================================================
 * 코드명   : T05_C_LoRa_A_Gateway
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 5주(2)를 MQTT 대신 LoRa로 (A 게이트웨이 = MQTT 앱 모니터 역할)
 * 구현 기능: B(115)가 터치마다 보내는 @TOUCH#<횟수>,<색>! 를 받아
 *            "[Progress] 횟수"(Progress 판넬 대체), "[Text Log] 색"(Text Log 판넬 대체) 출력.
 *            A 시리얼에서 1 / 2 / reset 입력 → B로 전송 (B 쪽 방향 모드 원격 변경, 횟수 초기화).
 *            ※ 과제 원문은 1/2를 NodeMCU(B) 시리얼에서 입력 → B 시리얼에서도 그대로 입력 가능.
 * 장/주차  : 14장 LoRa + 5장 디지털 입력 / 과제 5주(2)
 * 출처     : survey/TASKS.md 5.png, LORA_PROTOCOL.md §3·§4
 * 준비 부품: NodeMCU 1, RYLR896 1   (짝: T05_C_LoRa_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 2 / 1 / reset
 * 예상 출력:
 *   [A 모니터]                            [B 모니터]
 *                                         (터치) 터치 횟수: 1, 색: 빨간색
 *   [수신] @TOUCH#1,RED! (RSSI -40)       [송신] @TOUCH#1,RED!
 *   [Progress] 1
 *   [Text Log] 빨간색
 *   > 2                                   [수신] 2 (보낸 주소 116 …) → 역방향 모드
 *   [송신] 2                              [송신] @MODE#2!
 *   [수신] @MODE#2!  → B 모드: 역방향
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORKID
 * 원본 대비: 과제 원문의 MQTT 발행 → LoRa 전송으로 대체 (교수님 원본 코드 없음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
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

// 영문 색 코드 → 한글 (Text Log 표시용)
String korName(String c) {
  if (c == "OFF")    return "끄기";
  if (c == "RED")    return "빨간색";
  if (c == "GREEN")  return "초록색";
  if (c == "YELLOW") return "노란색";
  if (c == "BLUE")   return "파란색";
  if (c == "WHITE")  return "백색";
  return c;
}

// B 메시지 해석: @TOUCH#n,COLOR!  /  @MODE#1!  /  @ERR#..!
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  int sep = rx.indexOf('#');
  if (!(rx.startsWith("@") && rx.endsWith("!") && sep > 0)) return;
  String name = rx.substring(1, sep);
  String value = rx.substring(sep + 1, rx.length() - 1);
  if (name == "TOUCH") {
    int comma = value.indexOf(',');
    Serial.println("[Progress] " + value.substring(0, comma));          // 터치 횟수
    Serial.println("[Text Log] " + korName(value.substring(comma + 1))); // 색
  }
  else if (name == "MODE") Serial.println("B 모드: " + String(value == "1" ? "정방향" : "역방향"));
  else Serial.println(name + " : " + value);
}

void setup() {
  Serial.begin(115200);
  loraSetup(); // 주소 116
  Serial.println("=== 과제 5주 LoRa판 A(모니터): 1=정방향, 2=역방향, reset ===");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "1" || cmd == "2" || cmd.equalsIgnoreCase("reset")) {
      Serial.println("> " + cmd);
      loraSend(PEER_ADDRESS, cmd);
    } else if (cmd.length() > 0) {
      Serial.println("1 / 2 / reset 만 입력");
    }
  }
}
