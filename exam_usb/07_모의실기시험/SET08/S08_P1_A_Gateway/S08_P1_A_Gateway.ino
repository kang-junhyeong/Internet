/*
 * ==================================================================
 * 코드명   : S08_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET08 문제1 A 보드(인증 서버) [예상]
 * 구현 기능: B(115)가 보낸 "@UID#A1B2C3D4!" 를 등록 목록과 비교 → "@AUTH#OK!" / "@AUTH#NO!" 회신
 *            시리얼 "Access Granted !!!! (A1B2C3D4)" / "Access Denied !!!! (...)", LCD 1행 UID, 2행 GRANTED/DENIED
 *            시리얼 명령: LIST(목록 출력), ADD(마지막 거부 UID 등록), DEL <UID>(삭제), STAT(승인/거부 횟수)
 * 장/주차  : 14장 LoRa(13주) + 11장 NFC(12주) + 10장 I2C LCD(11주)
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4, 교재 실험 11-2(등록 UID 비교 "Access Granted"),
 *            04_LoRa_집중대비/08_종합제어/L08_01_NFCAuth_A_Gateway 구조 참고
 * 준비 부품: NodeMCU 1, RYLR896 1, I2C 문자 LCD 16x2 1   (상대 보드: S08_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)  (A는 NFC가 없으므로 표준 핀)
 *            LCD SCL-D1, SDA-D2, VCC-VIN, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : B→A "@UID#A1B2C3D4!"  /  A→B "@AUTH#OK!" 또는 "@AUTH#NO!"
 * 입력 예시/예상 출력:
 *   [A 모니터 116]                              [B 모니터 115]
 *   등록 UID 2개: A1B2C3D4 11223344              카드 UID : A1B2C3D4
 *   [수신] @UID#A1B2C3D4! (RSSI -40)            [송신] @UID#A1B2C3D4!
 *   Access Granted !!!! (A1B2C3D4)
 *   [송신] @AUTH#OK!                            [수신] @AUTH#OK! → 승인: LED 3초 켜짐
 *   [수신] @UID#0A11FF20! → Access Denied !!!! (0A11FF20) → [송신] @AUTH#NO!
 *   > ADD → 0A11FF20 등록 (3개)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 등록 UID 목록(regUid), 최대 등록 수
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (A)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (B)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define MAX_UID      10      // 최대 등록 수
// 등록 UID (대문자 16진수 8자리). 시험 전 B 모니터에 찍힌 자기 카드 UID로 바꾸기
String regUid[MAX_UID] = {"A1B2C3D4", "11223344"};
int regCount = 2;            // 위 목록에 실제로 넣은 개수
#define lcdAddress 0x27
// ===== [수정 구간 끝] =====

#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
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
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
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
// ===== LoRa 공통 코드 블록 끝 =====

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(lcdAddress, 16, 2);

String lastDenied = "";      // 마지막 거부 UID (ADD 명령용)
int grantCount = 0;          // 승인 횟수
int denyCount = 0;           // 거부 횟수

// LCD 두 줄 표시
void lcdShow(String line0, String line1) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line0.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line1.substring(0, 16));
}

// 등록 목록에서 UID 위치 찾기 (없으면 -1)
int findUid(String uid) {
  for (int i = 0; i < regCount; i++) {
    if (regUid[i] == uid) return i;
  }
  return -1;
}

// 등록 목록 출력
void printList() {
  Serial.print("등록 UID " + String(regCount) + "개:");
  for (int i = 0; i < regCount; i++) Serial.print(" " + regUid[i]);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcdShow("NFC Auth Server", "Booting...");
  delay(200);
  Serial.println();
  loraSetup();
  printList();
  Serial.println("명령: LIST / ADD / DEL <UID> / STAT");
  lcdShow("NFC Auth Server", "Waiting card");
}

void loop() {
  // 1) B에서 온 UID 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) 시리얼 관리 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.length() > 0) processSerial(cmd);
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// B 프레임 처리: UID → 인증 결과 회신
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx) || frameCmd != "UID") {
    Serial.println("(UID 프레임 아님 — 무시)");
    return;
  }
  String uid = frameVal;
  uid.toUpperCase();
  if (findUid(uid) >= 0) {
    grantCount++;
    Serial.println("Access Granted !!!! (" + uid + ")");
    lcdShow("UID:" + uid, "GRANTED");
    loraSend(PEER_ADDRESS, makeFrame("AUTH", "OK"));
  } else {
    denyCount++;
    lastDenied = uid;
    Serial.println("Access Denied !!!! (" + uid + ")  → 등록하려면 ADD");
    lcdShow("UID:" + uid, "DENIED");
    loraSend(PEER_ADDRESS, makeFrame("AUTH", "NO"));
  }
}

// 시리얼 관리 명령: LIST / ADD / DEL <UID> / STAT
void processSerial(String cmd) {
  Serial.println("> " + cmd);
  if (cmd == "LIST") {
    printList();
  } else if (cmd == "ADD") {
    if (lastDenied == "") Serial.println("거부된 UID가 아직 없음");
    else if (findUid(lastDenied) >= 0) Serial.println("이미 등록됨");
    else if (regCount >= MAX_UID) Serial.println("목록 가득 참 (MAX_UID)");
    else {
      regUid[regCount++] = lastDenied;
      Serial.println(lastDenied + " 등록 (" + String(regCount) + "개)");
      lcdShow("ADD " + lastDenied, "Total " + String(regCount));
    }
  } else if (cmd.startsWith("DEL ")) {
    String uid = cmd.substring(4);
    uid.trim();
    int k = findUid(uid);
    if (k < 0) Serial.println("목록에 없음: " + uid);
    else {
      for (int i = k; i < regCount - 1; i++) regUid[i] = regUid[i + 1];   // 뒤 항목을 앞으로
      regCount--;
      Serial.println(uid + " 삭제 (" + String(regCount) + "개)");
    }
  } else if (cmd == "STAT") {
    Serial.println("승인 " + String(grantCount) + "회 / 거부 " + String(denyCount) + "회");
    lcdShow("OK:" + String(grantCount) + " NO:" + String(denyCount), "Reg:" + String(regCount));
  } else {
    Serial.println("명령: LIST / ADD / DEL <UID> / STAT");
  }
}
// ===== [명령 처리 끝] =====
