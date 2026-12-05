/*
 * ==================================================================
 * 코드명   : S03_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET03 문제 1 (A 보드 = 요청측)
 * 구현 기능: LoRa 원격 센서 요청 (과제 6주 dhtTemp/dhtHumi/dhtTempHumi/tmp36Temp 의 LoRa 판)
 *            ① A 시리얼에 GET TEMP / GET HUMI / GET ALL / GET TMP36 입력 → B(301)로 전송
 *            ② B 응답 "TEMP=24.5" 등을 받아 "온도: 24.5 C (왕복 820 ms)" 형식으로 출력
 *            ③ 3초 안에 응답 없으면 "[재전송] GET TEMP" 1회, 그래도 없으면 "[실패] 응답 없음"
 *            ④ GET 으로 시작하지 않는 입력은 전송하지 않고 "형식 오류" 출력
 * 장/주차  : 14장 LoRa / 13주 + 6장 DHT22·TMP36 / 6주
 * 출처     : 자체 작성 — SET03/PROBLEM.md, task/6.png(과제 6주) 명령 구조, LORA_PROTOCOL.md §3·§4(ACK/타임아웃),
 *            교수님 sendData()/AT 설정 순서(교재 실험 14-3)
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: S03_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 300 / 상대 301 / NETWORKID 8 / 920.9MHz
 * 메시지   : A→B "GET TEMP|HUMI|ALL|TMP36" / B→A "TEMP=24.5", "HUMI=40.1", "ALL=24.5,40.1", "TMP36=23.8",
 *            "ERR=SENSOR"(DHT 실패), "ERR=CMD"(모르는 항목)
 * 입력 예시/예상 출력:
 *   [A 모니터] > GET TEMP                [B 모니터] [수신] GET TEMP (RSSI -42)
 *              [송신] GET TEMP                     [송신] TEMP=24.5
 *              [수신] TEMP=24.5 (RSSI -41)
 *              온도: 24.5 C (왕복 820 ms)
 *   GET ALL   → 온도: 24.5 C / 습도: 40.1 %      GET TMP36 → TMP36 온도: 23.8 C
 *   GET LIGHT → 오류: 모르는 항목 (CMD)          hello     → 형식 오류: GET TEMP|HUMI|ALL|TMP36
 *   (B 꺼짐)  → [재전송] GET TEMP → [실패] 응답 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, REPLY_TIMEOUT, MAX_RETRY
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   300     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 301     // 상대 LoRa 주소 (B)
#define NETWORK_ID   8       // 두 보드 동일
const unsigned long REPLY_TIMEOUT = 3000;  // 응답 대기(ms)
const int MAX_RETRY = 1;                   // 재전송 횟수
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
  }
  return response;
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

// 상대에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기
}

// +RCV 한 줄에서 데이터만 꺼냄 (길이 필드 사용). +RCV가 아니면 ""
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}


String lastReq = "";             // 마지막 요청 (재전송용)
bool waiting = false;            // 응답 대기 중
int retryCount = 0;              // 재전송한 횟수
unsigned long sendTime = 0;      // 마지막 전송 시각
unsigned long firstSendTime = 0; // 첫 전송 시각 (왕복 시간 계산)

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[A] 명령: GET TEMP / GET HUMI / GET ALL / GET TMP36");
}

void loop() {
  // 1) B 응답 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 입력 → 요청 전송
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) sendRequest(cmd);
  }

  // 3) 타임아웃 → 재전송 / 실패
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    if (retryCount < MAX_RETRY) {
      retryCount++;
      Serial.println("[재전송] " + lastReq);
      loraSend(PEER_ADDRESS, lastReq);
      sendTime = millis();
    } else {
      waiting = false;
      Serial.println("[실패] 응답 없음");
    }
  }
}

// 요청 형식 검사 후 전송
void sendRequest(String cmd) {
  Serial.println("> " + cmd);
  cmd.toUpperCase();                         // get temp 도 허용
  if (!cmd.startsWith("GET ")) {
    Serial.println("형식 오류: GET TEMP|HUMI|ALL|TMP36");
    return;
  }
  lastReq = cmd;
  retryCount = 0;
  loraSend(PEER_ADDRESS, cmd);
  waiting = true;
  sendTime = millis();
  firstSendTime = sendTime;
}

// ===== [시험 수정 구간: 응답 처리] =====
// B 응답을 사람이 읽는 형식으로 출력
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!waiting) {
    Serial.println("(요청하지 않은 응답 — 무시)");
    return;
  }
  waiting = false;
  String rtt = " (왕복 " + String(millis() - firstSendTime) + " ms)";
  int eq = rx.indexOf('=');
  if (eq < 0) { Serial.println("알 수 없는 응답: " + rx); return; }
  String name = rx.substring(0, eq);
  String value = rx.substring(eq + 1);
  if (name == "TEMP")       Serial.println("온도: " + value + " C" + rtt);
  else if (name == "HUMI")  Serial.println("습도: " + value + " %" + rtt);
  else if (name == "TMP36") Serial.println("TMP36 온도: " + value + " C" + rtt);
  else if (name == "ALL") {
    int c = value.indexOf(',');
    Serial.println("온도: " + value.substring(0, c) + " C / 습도: " + value.substring(c + 1) + " %" + rtt);
  }
  else if (name == "ERR") {
    if (value == "SENSOR") Serial.println("오류: 센서 읽기 실패 (SENSOR)");
    else if (value == "CMD") Serial.println("오류: 모르는 항목 (CMD)");
    else Serial.println("오류: " + value);
  }
  else Serial.println("알 수 없는 응답: " + rx);
}
// ===== [수정 구간 끝] =====
