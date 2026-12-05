/*
 * ==================================================================
 * 코드명   : L08_01_NFCAuth_A_Gateway
 * 분류     : [자체] 보충/응용 (교재 실험 11-2 "Access Granted/Denied" 판정을 게이트웨이로 이동 + 14-3 구조)
 * 구현 기능: 엔드노드(115)가 보낸 "@UID#XXXXXXXX!" 를 등록 목록과 비교 →
 *            등록됨: "Access Granted !!!!" 출력 + "@AUTH#OK!" 회신 / 미등록: "Access Denied !!!!" + "@AUTH#NO!"
 *            시리얼 명령: LIST(목록), ADD(마지막 UID 등록), ADD XXXXXXXX(직접 등록), DEL XXXXXXXX(삭제)
 * 장/주차  : 11장 SPI/NFC + 14장 LoRa / 12주·13주
 * 출처     : original_code/CH11/CH11-02_MyUidReg_book.txt (등록 UID 비교, 출력 문구),
 *            original_code/CH14/CH14-06_RxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)  (A는 NFC가 없으므로 표준 배치)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LIST  /  ADD  /  ADD 0A11FF20  /  DEL A1B2C3D4
 * 예상 출력:
 *   [A 모니터]                                    [B 모니터]
 *   등록 UID 2개                                   카드 UID : A1B2C3D4
 *   [수신] @UID#A1B2C3D4! (from 115, RSSI -40)     [송신] @UID#A1B2C3D4!
 *   ------------------------------------ !!
 *   Access Granted !!!!
 *   [송신] @AUTH#OK!                               [수신] @AUTH#OK! → 승인: LED 2초 켜짐
 *   [수신] @UID#0A11FF20! (from 115, RSSI -41)     [송신] @UID#0A11FF20!
 *   Access Denied !!!!
 *   [송신] @AUTH#NO!                               [수신] @AUTH#NO! → 거부: LED 3번 깜빡임
 *   > ADD
 *   등록: 0A11FF20 (총 3개)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 등록 UID 목록(allowList)
 * 원본 대비: 교재는 첫 태그 1개만 등록(myTag) → 여기서는 목록 배열 + 시리얼로 추가/삭제 (RAM, 리셋 시 초기화)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A = 게이트웨이)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B = 엔드노드)
#define NETWORK_ID   6       // 두 보드 동일

#define MAX_UID 10                       // 최대 등록 개수
String allowList[MAX_UID] = {            // 등록된 UID (대문자 8자리, 본인 카드 UID로 바꿀 것)
  "A1B2C3D4",
  "12345678"
};
int allowCount = 2;                      // 위에 적은 개수

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

String frameCmd = "";
String frameVal = "";
String lastUid = "";         // 마지막으로 받은 UID (ADD 명령용)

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

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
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

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// UID가 목록에 있으면 그 위치, 없으면 -1
int findUid(String uid) {
  for (int i = 0; i < allowCount; i++) {
    if (allowList[i] == uid) return i;
  }
  return -1;
}

// 목록 출력
void printList() {
  Serial.println("등록 UID " + String(allowCount) + "개");
  for (int i = 0; i < allowCount; i++) Serial.println("  " + String(i + 1) + ". " + allowList[i]);
}

// UID 등록
void addUid(String uid) {
  uid.toUpperCase();
  if (uid.length() == 0)        { Serial.println("등록할 UID 없음 (카드를 먼저 태그)"); return; }
  if (findUid(uid) >= 0)        { Serial.println("이미 등록됨: " + uid); return; }
  if (allowCount >= MAX_UID)    { Serial.println("목록이 가득 참"); return; }
  allowList[allowCount++] = uid;
  Serial.println("등록: " + uid + " (총 " + String(allowCount) + "개)");
}

// UID 삭제 (뒤의 항목을 한 칸씩 당김)
void delUid(String uid) {
  uid.toUpperCase();
  int k = findUid(uid);
  if (k < 0) { Serial.println("목록에 없음: " + uid); return; }
  for (int i = k; i < allowCount - 1; i++) allowList[i] = allowList[i + 1];
  allowCount--;
  Serial.println("삭제: " + uid + " (총 " + String(allowCount) + "개)");
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  printList();
  Serial.println("명령: LIST / ADD / ADD <UID> / DEL <UID>");
}

void loop() {
  // 1) 카드 UID 수신 → 판정 → 회신
  String rx = loraReceive();
  if (rx.length() > 0 && parseFrame(rx) && frameCmd == "UID") {
    lastUid = frameVal;
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    Serial.println("------------------------------------ !!");
    if (findUid(frameVal) >= 0) {
      Serial.println("Access Granted !!!!");
      loraSend(rxAddress, makeFrame("AUTH", "OK"));   // 보낸 쪽 주소로 회신
    } else {
      Serial.println("Access Denied !!!!");
      loraSend(rxAddress, makeFrame("AUTH", "NO"));
    }
  }

  // 2) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "LIST")              printList();
    else if (cmd == "ADD")          addUid(lastUid);
    else if (cmd.startsWith("ADD ")) addUid(cmd.substring(4));
    else if (cmd.startsWith("DEL ")) delUid(cmd.substring(4));
    else if (cmd.length() > 0)      Serial.println("명령: LIST / ADD / ADD <UID> / DEL <UID>");
  }
}
