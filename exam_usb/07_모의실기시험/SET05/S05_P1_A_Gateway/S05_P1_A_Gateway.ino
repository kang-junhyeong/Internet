/*
 * ==================================================================
 * 코드명   : S05_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET05 문제 1 (A 보드 = 모니터링/경보측)
 * 구현 기능: B(502)가 주기적으로 보내는 텔레메트리 "SEQ=12,T=24.5,H=40.1,POT=512" 수신·해석
 *            ① "[#12] T=24.5C H=40.1% POT=512" 출력
 *            ② POT ≥ POT 임계값(700) 또는 T ≥ 온도 임계값(30.0) → 경보 LED(D7) ON + "ALARM ON (...)" (상태가 바뀔 때 1회)
 *               둘 다 아래로 내려가면 LED OFF + "ALARM OFF"
 *            ③ SEQ 가 건너뛰면 "[손실] n개 누락", 주기×3+2초 동안 수신 없으면 "LINK LOST" (1회)
 *            ④ 명령: PERIOD n → B에 "SET PERIOD=n" 전송(B가 "ACK PERIOD=n" 회신) / STOP / START / NOW → B로 전달
 *                    POTTH n / TEMPTH x → A의 임계값 변경 (로컬)
 * 장/주차  : 14장 LoRa / 13주 + 6장 아날로그 입력·DHT22 + 4장 디지털 출력
 * 출처     : 자체 작성 — SET05/PROBLEM.md, LORA_PROTOCOL.md §3, 교수님 sendData()/AT 순서(교재 실험 14-3)
 * 준비 부품: NodeMCU 1, RYLR896 1, LED 1 + 220Ω   (상대 보드: S05_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            경보 LED(+)-220Ω-D7(GPIO13), LED(-)-GND   (D5는 LoRa 사용)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 501 / 상대 502 / NETWORKID 6 / 920.9MHz
 * 메시지   : B→A "SEQ=n,T=24.5,H=40.1,POT=512" (DHT 실패 시 T=ERR,H=ERR), "ACK PERIOD=10", "ACK STOP", "ACK START", "ERR PERIOD"
 *            A→B "SET PERIOD=n", "STOP", "START", "NOW"
 * 입력 예시/예상 출력:
 *   [A 모니터] [#1] T=24.5C H=40.1% POT=512            [B 모니터] [송신] SEQ=1,T=24.5,H=40.1,POT=512
 *              (가변저항 돌림) [#2] T=24.5C H=40.1% POT=812
 *              ALARM ON (POT 812 >= 700)  ← LED ON
 *   PERIOD 10 → [송신] SET PERIOD=10 → [수신] ACK PERIOD=10 → 주기 변경 확인: 10초
 *   POTTH 900 → POT 임계값 = 900           (B 전원 끔) → LINK LOST
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 임계값 기본값, ALARM_PIN, 기본 주기(B와 같게)
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   501     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 502     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6
#define ALARM_PIN    D7      // 경보 LED
int potThreshold = 700;      // POT 경보 임계값 (0~1023)
float tempThreshold = 30.0;  // 온도 경보 임계값(℃)
int periodSec = 5;           // B 전송 주기(초) — B 기본값과 같게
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


long lastSeq = -1;               // 마지막 받은 SEQ (-1 = 아직 없음)
bool alarmOn = false;            // 경보 상태
unsigned long lastRxTime = 0;    // 마지막 텔레메트리 수신 시각
bool linkLost = false;           // LINK LOST 출력했는지
bool stopped = false;            // STOP 명령으로 B 전송을 멈춘 상태인지

// "SEQ=1,T=24.5,..." 에서 key 값 꺼내기 (",POT=" 처럼 앞에 콤마를 붙여 찾음 → "T="가 "POT="에 걸리지 않음)
String getValue(String data, String key) {
  String s = "," + data;
  String k = "," + key + "=";
  int p = s.indexOf(k);
  if (p < 0) return "";
  int start = p + k.length();
  int end = s.indexOf(',', start);
  if (end < 0) end = s.length();
  return s.substring(start, end);
}

// 경보 판단 → 상태가 바뀔 때만 출력
void checkAlarm(int pot, float t, bool tempOk) {
  bool potHigh = (pot >= potThreshold);
  bool tempHigh = tempOk && (t >= tempThreshold);
  bool newAlarm = potHigh || tempHigh;
  if (newAlarm && !alarmOn) {
    String why = "";
    if (potHigh) why += "POT " + String(pot) + " >= " + String(potThreshold);
    if (tempHigh) why += (why.length() > 0 ? ", " : "") + String("T ") + String(t, 1) + " >= " + String(tempThreshold, 1);
    Serial.println("ALARM ON (" + why + ")");
  } else if (!newAlarm && alarmOn) {
    Serial.println("ALARM OFF");
  }
  alarmOn = newAlarm;
  digitalWrite(ALARM_PIN, alarmOn ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(ALARM_PIN, OUTPUT);
  digitalWrite(ALARM_PIN, LOW);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("[A] 명령: PERIOD n / STOP / START / NOW / POTTH n / TEMPTH x");
  lastRxTime = millis();
}

void loop() {
  // 1) 수신
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) processCommand(cmd);
  }

  // 3) 링크 끊김 감시
  if (!stopped && !linkLost && millis() - lastRxTime > (unsigned long)periodSec * 3000UL + 2000UL) {
    linkLost = true;
    Serial.println("LINK LOST");
  }
}

// ===== [시험 수정 구간: 수신 처리] =====
// B 메시지 처리: 텔레메트리 / ACK / ERR
void processRx(String rx) {
  lastRxTime = millis();
  if (linkLost) { linkLost = false; Serial.println("LINK OK"); }
  if (rx.startsWith("SEQ=")) {
    long seq = getValue(rx, "SEQ").toInt();
    String tStr = getValue(rx, "T");
    String hStr = getValue(rx, "H");
    int pot = getValue(rx, "POT").toInt();
    if (lastSeq >= 0 && seq > lastSeq + 1) Serial.println("[손실] " + String(seq - lastSeq - 1) + "개 누락");
    lastSeq = seq;
    Serial.println("[#" + String(seq) + "] T=" + tStr + "C H=" + hStr + "% POT=" + String(pot) + " (RSSI " + String(rxRSSI) + ")");
    bool tempOk = (tStr != "ERR" && tStr.length() > 0);
    checkAlarm(pot, tStr.toFloat(), tempOk);
  } else if (rx.startsWith("ACK PERIOD=")) {
    periodSec = rx.substring(11).toInt();
    Serial.println("[수신] " + rx + " → 주기 변경 확인: " + String(periodSec) + "초");
  } else {
    Serial.println("[수신] " + rx);
  }
}

// A 명령 처리
void processCommand(String cmd) {
  cmd.toUpperCase();
  if (cmd.startsWith("PERIOD ")) {
    int p = cmd.substring(7).toInt();
    if (p < 2 || p > 60) { Serial.println("범위 오류: PERIOD 2~60"); return; }
    loraSend(PEER_ADDRESS, "SET PERIOD=" + String(p));
  } else if (cmd == "STOP" || cmd == "START" || cmd == "NOW") {
    loraSend(PEER_ADDRESS, cmd);
    if (cmd == "STOP") stopped = true;         // 정지 중에는 LINK LOST 감시 안 함
    if (cmd == "START") { stopped = false; linkLost = false; lastRxTime = millis(); }
  } else if (cmd.startsWith("POTTH ")) {
    potThreshold = cmd.substring(6).toInt();
    Serial.println("POT 임계값 = " + String(potThreshold));
  } else if (cmd.startsWith("TEMPTH ")) {
    tempThreshold = cmd.substring(7).toFloat();
    Serial.println("온도 임계값 = " + String(tempThreshold, 1));
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
}
// ===== [수정 구간 끝] =====
