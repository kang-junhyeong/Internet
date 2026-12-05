/*
 * ==================================================================
 * 코드명   : T11_03_LoRa_NFC_A_TagNode
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 11주(1) 변형: NFC 날짜/시간 쓰기 결과·UID 를 LoRa 로 상대 보드에 전송 (태그 보드)
 * 구현 기능: T11_02(오프라인 소프트 시계)와 같은 기능 1~4 + 5(섹터 15 날짜/시간 읽기)를
 *            ① 이 보드 시리얼 또는 ② 상대 보드(B)가 LoRa 로 보낸 명령으로 선택 → 태그를 대면 실행 → 결과를 B 에 LoRa 로 전송
 *              1 = 블록 62 상위 10바이트 날짜, 블록 61 상위 8바이트 시간 쓰기 → "RES=WRITE,<UID>,OK,2026/12/09 10:15:07"
 *              2 / 3 = 블록 62 / 61 상위 바이트 지우기 → "RES=ERASE62,<UID>,OK" / "RES=ERASE61,<UID>,OK"
 *              4 = 태그 정보(이 보드 시리얼에 전체 덤프) → B 에는 "RES=INFO,<UID>,<태그종류>"
 *              5 = 블록 62/61 읽기 → "RES=READ,<UID>,2026/12/09,10:15:07"
 *              0 = 기능 해제. 기능 선택 전(0)에 태그를 대면 "TAG,<UID>" 만 전송 (UID 알림)
 *            시계 맞추기: "2026/12/09 10:15:00" 또는 "T2026/12/09 10:15:00" (이 보드 시리얼 또는 B 에서) → "RES=CLOCK,OK,..."
 * 장/주차  : 11장 SPI·NFC + 14장 LoRa / 과제 11주(1) 변형 (LoRa 확정 출제 대비)
 * 출처     : survey/TASKS.md 11.png, LORA_PROTOCOL.md §3(공통 블록)·§5("LoRa + NFC(RC522)": LoRa 를 D3/D4 로 이동),
 *            original_code/CH11/CH11-03 (writeBlock/readBlock), original_code/CH14 sendData(), T11_02 소프트 시계
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE Classic 1K 태그, RYLR896 1   (상대 보드: T11_03_LoRa_NFC_B_Monitor)
 * 라이브러리: SPI(코어 내장), MFRC522, SoftwareSerial(코어 내장)
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V3, GND-GND
 *            RYLR896 VDD-3V3(5V 금지), GND-GND, TXD → D3(GPIO0), RXD ← D4(GPIO2)
 *            ★ RC522 가 D5~D8(하드웨어 SPI)과 D0 를 쓰므로 LoRa 기본 핀(D6/D5)을 쓸 수 없음 → 프로토콜 §5 에 따라 D3/D4 로 이동
 *            ★ D3(GPIO0)·D4(GPIO2)는 부팅 시 HIGH 여야 함: LoRa TXD 는 평소 HIGH 라 보통 정상 부팅.
 *              부팅이 안 되면(시리얼에 아무것도 안 나옴) LoRa TXD 선을 뺀 채 리셋 → 부팅 후 다시 꽂기
 *            ★ 온보드 LED(D4)는 LoRa 송신 때 깜박일 수 있음(정상)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 권장 (No line ending 이어도 0.2초 타임아웃으로 처리)
 * 주소     : 이 보드 116 / 상대 115 / NETWORKID 6
 * 메시지   : B→A "1"~"5", "0", "T2026/12/09 10:15:00"   /   A→B "RES=...", "TAG,<UID>"
 * 입력 예시/예상 출력:
 *   [A(태그 보드) 모니터]                               [B 모니터]
 *                                                       > 1  → [송신] 1
 *   [수신] 1 (from 115) → 기능 1 선택, 태그를 대주세요
 *   (태그) 태그 선택 됨 UID=04A1B2C3 / 블록 62 쓴 후 ...   [수신] RES=WRITE,04A1B2C3,OK,2026/12/09 10:15:07
 *   [송신] RES=WRITE,04A1B2C3,OK,2026/12/09 10:15:07       → 쓰기 성공 UID 04A1B2C3 : 2026/12/09 10:15:07
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 블록 번호/길이, 지우기 값
 * 원본 대비: 해당 없음(자체 작성). 4번은 B 로는 UID·종류만 보냄(전체 덤프는 LoRa 페이로드 한도 240바이트를 넘으므로 이 보드 시리얼에만).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소 (태그 보드)
#define PEER_ADDRESS 115     // 상대 LoRa 주소 (모니터 보드)
#define NETWORK_ID   6       // 두 보드 동일
#define RST_PIN  16          // RC522 RST = D0
#define SS_PIN   15          // RC522 SS  = D8
int DATE_BLOCK = 62;         // 날짜 블록 (섹터 15)
int TIME_BLOCK = 61;         // 시간 블록 (섹터 15)
const int DATE_LEN = 10;     // "2026/11/10"
const int TIME_LEN = 8;      // "hh:mm:ss"
const byte ERASE_BYTE = 0x00;// 지우기 값 (공백이면 ' ')
// ===== [수정 구간 끝] =====
// ※ 아래 공통 블록의 RxPin/TxPin 은 이 보드에서 D3(GPIO0)/D4(GPIO2) 로 바뀌어 있음 (RC522 와 충돌 회피)

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
#include <SoftwareSerial.h>
#define RxPin 0              // D3(GPIO0) ← LoRa TXD   [이 보드 변경: RC522 가 D5~D8 사용, 프로토콜 §5]
#define TxPin 2              // D4(GPIO2) → LoRa RXD   [이 보드 변경]
SoftwareSerial Serial2(RxPin, TxPin);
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
// ===== LoRa 공통 코드 블록 끝 =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
MFRC522::MIFARE_Key key;          // 인증 키
unsigned char readBlockData[18];  // 블록 읽기 버퍼 (16 + CRC 2)
char choice = 0;                  // 기능 번호 '1'~'5' (0 = 선택 안 됨)

// 소프트웨어 시계 (기준 날짜 + 기준 초 + 기준 millis) — T11_02 와 동일
int clkYear = 2026, clkMonth = 1, clkDay = 1;
long clkSec = 0;
unsigned long clkMillis = 0;

// 해당 월의 날 수 (윤년 포함)
int daysInMonth(int y, int m) {
  if (m == 2) return ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : 28;
  if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
  return 31;
}

// 2자리 0 채움
String two(int v) {
  return (v < 10 ? "0" : "") + String(v);
}

// 현재 날짜 "YYYY/MM/DD", 시간 "hh:mm:ss"
void getNow(String &dateStr, String &timeStr) {
  unsigned long total = clkSec + (millis() - clkMillis) / 1000;
  int y = clkYear, m = clkMonth, d = clkDay;
  unsigned long days = total / 86400;
  for (unsigned long i = 0; i < days; i++) {
    d++;
    if (d > daysInMonth(y, m)) { d = 1; m++; if (m > 12) { m = 1; y++; } }
  }
  unsigned long s = total % 86400;
  dateStr = String(y) + "/" + two(m) + "/" + two(d);
  timeStr = two(s / 3600) + ":" + two((s / 60) % 60) + ":" + two(s % 60);
}

// 시계 설정
void setClock(int y, int mo, int d, int h, int mi, int s) {
  clkYear = y; clkMonth = mo; clkDay = d;
  clkSec = (long)h * 3600 + mi * 60 + s;
  clkMillis = millis();
}

// 컴파일 시각으로 시계 초기화
void setClockFromCompileTime() {
  String dt = __DATE__;   // "Dec  9 2026"
  String tm = __TIME__;   // "10:15:00"
  String months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int mo = months.indexOf(dt.substring(0, 3)) / 3 + 1;
  setClock(dt.substring(7, 11).toInt(), mo, dt.substring(4, 6).toInt(),
           tm.substring(0, 2).toInt(), tm.substring(3, 5).toInt(), tm.substring(6, 8).toInt());
}

// "2026/11/10 14:30:00" (앞 T 허용) 이면 시계를 맞추고 true
boolean trySetClock(String s) {
  if (s.length() > 0 && (s[0] == 'T' || s[0] == 't')) s = s.substring(1);
  s.trim();
  if (s.length() < 19 || s[4] != '/' || s[7] != '/' || s[13] != ':' || s[16] != ':') return false;
  int y = s.substring(0, 4).toInt(), mo = s.substring(5, 7).toInt(), d = s.substring(8, 10).toInt();
  int h = s.substring(11, 13).toInt(), mi = s.substring(14, 16).toInt(), sec = s.substring(17, 19).toInt();
  if (mo < 1 || mo > 12 || d < 1 || d > daysInMonth(y, mo) || h > 23 || mi > 59 || sec > 59) return false;
  setClock(y, mo, d, h, mi, sec);
  return true;
}

// UID 를 HEX 문자열로 (예 "04A1B2C3")
String uidString() {
  String s = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) s += "0";
    s += String(mfrc522.uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// 명령 하나 처리 (이 보드 시리얼 / LoRa 공통). fromLoRa 면 결과를 B 로 회신
void handleCommand(String in, bool fromLoRa) {
  in.trim();
  if (in.length() == 0) return;
  if (trySetClock(in)) {
    String ds, ts;
    getNow(ds, ts);
    Serial.println("시계 설정 완료 : " + ds + " " + ts);
    if (fromLoRa) loraSend(PEER_ADDRESS, "RES=CLOCK,OK," + ds + " " + ts);
    return;
  }
  if (in.length() == 1 && in[0] >= '0' && in[0] <= '5') {
    choice = (in[0] == '0') ? 0 : in[0];
    if (choice == 0) Serial.println("기능 해제 (태그를 대면 UID 만 전송)");
    else Serial.println("기능 " + in + " 선택 → 태그를 대주세요 !!!");
    return;
  }
  Serial.println("입력 오류: 0~5 또는 2026/12/09 10:15:00");
  if (fromLoRa) loraSend(PEER_ADDRESS, "RES=ERR,INPUT");
}

// 메뉴 출력
void printMenu() {
  Serial.println("===============================================");
  Serial.println("1. 날짜(블록 62 상위 10바이트) / 시간(블록 61 상위 8바이트) 쓰기");
  Serial.println("2. 블록 62 상위 10바이트 지우기   3. 블록 61 상위 8바이트 지우기");
  Serial.println("4. 태그 정보 출력(전체 덤프)      5. 블록 62/61 날짜·시간 읽기");
  Serial.println("0. 기능 해제   ※ 시계 맞추기: 2026/12/09 10:15:00");
  Serial.println("===============================================");
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(200);
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;   // 기본 키 FF×6
  setClockFromCompileTime();
  delay(100);
  Serial.println();
  loraSetup();
  printMenu();
  String ds, ts;
  getNow(ds, ts);
  Serial.println("현재 시각(컴파일 시각 기준) : " + ds + " " + ts);
}

void loop() {
  // 1) 이 보드 시리얼 명령
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    handleCommand(in, false);
  }
  // 2) B 에서 LoRa 로 온 명령
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ") → ");
    handleCommand(rx, true);
  }

  // 3) 태그 감지
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String uid = uidString();
  Serial.println("태그 선택 됨 UID=" + uid);

  if (choice == 0) {                                   // 기능 미선택 → UID 알림만
    loraSend(PEER_ADDRESS, "TAG," + uid);
    mfrc522.PICC_HaltA();
    return;
  }
  if (choice == '4') {                                 // 태그 정보
    MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    String typeName = String((const __FlashStringHelper*)mfrc522.PICC_GetTypeName(piccType));
    loraSend(PEER_ADDRESS, "RES=INFO," + uid + "," + typeName);
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));         // 이 보드 시리얼에 전체 덤프 (내부에서 HaltA)
    return;
  }

  String result;
  if (choice == '1') {
    String ds, ts;
    getNow(ds, ts);
    Serial.println("현재 시각 : " + ds + " " + ts);
    bool ok = writeTopBytes(DATE_BLOCK, ds, DATE_LEN) && writeTopBytes(TIME_BLOCK, ts, TIME_LEN);
    result = "RES=WRITE," + uid + (ok ? ",OK," + ds + " " + ts : ",FAIL");
  } else if (choice == '2') {
    result = "RES=ERASE" + String(DATE_BLOCK) + "," + uid + (eraseTopBytes(DATE_BLOCK, DATE_LEN) ? ",OK" : ",FAIL");
  } else if (choice == '3') {
    result = "RES=ERASE" + String(TIME_BLOCK) + "," + uid + (eraseTopBytes(TIME_BLOCK, TIME_LEN) ? ",OK" : ",FAIL");
  } else if (choice == '5') {
    String ds = readTopText(DATE_BLOCK, DATE_LEN);
    String ts = readTopText(TIME_BLOCK, TIME_LEN);
    Serial.println("태그 날짜 : " + ds + " / 시간 : " + ts);
    result = "RES=READ," + uid + "," + ds + "," + ts;
  }
  mfrc522.PICC_HaltA();      // 읽기 중단
  mfrc522.PCD_StopCrypto1(); // 인증 상태 해제
  Serial.println("---------------- Completion !!");
  loraSend(PEER_ADDRESS, result);   // 결과를 상대 보드로
}

// 블록 앞 len 바이트에 문자열 쓰기 (나머지 보존). 성공 true
bool writeTopBytes(int blockNumber, String text, int len) {
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 쓰기 취소"); return false; }
  for (int i = 0; i < len; i++) readBlockData[i] = (i < (int)text.length()) ? (byte)text[i] : ERASE_BYTE;
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return false; }
  Serial.print("블록 " + String(blockNumber) + " 쓴 후 : ");
  blockDataDisplay(blockNumber);
  return true;
}

// 블록 앞 len 바이트 지우기 (나머지 보존). 성공 true
bool eraseTopBytes(int blockNumber, int len) {
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 지우기 취소"); return false; }
  for (int i = 0; i < len; i++) readBlockData[i] = ERASE_BYTE;
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return false; }
  Serial.print("블록 " + String(blockNumber) + " 지운 후 : ");
  blockDataDisplay(blockNumber);
  return true;
}

// 블록 앞 len 바이트를 글자로 읽기 (인쇄 불가 글자는 '.', 실패 시 "ERR")
String readTopText(int blockNumber, int len) {
  if (readBlock(blockNumber, readBlockData) != 0) return "ERR";
  String s = "";
  for (int i = 0; i < len; i++) {
    char c = (char)readBlockData[i];
    s += (c >= 32 && c < 127) ? c : '.';
  }
  return s;
}

// 블록을 읽어 ASCII 와 HEX 로 출력
void blockDataDisplay(int blockNumber) {
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(); return; }
  for (int j = 0; j < 16; j++) {
    char c = (char)readBlockData[j];
    Serial.print((c >= 32 && c < 127) ? c : '.');
  }
  Serial.print("  [");
  for (int j = 0; j < 16; j++) {
    if (readBlockData[j] < 0x10) Serial.print("0");
    Serial.print(readBlockData[j], HEX);
    if (j < 15) Serial.print(" ");
  }
  Serial.println("]");
}

// 블록에 16바이트 쓰기 (교재 11-3 원문 함수: 0 성공, 2 트레일러, 3 인증실패, 4 쓰기실패)
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int  sectorNum =  blockNumber / 4;
  int  trailerBlock = sectorNum * 4 + 3;
  if (blockNumber % 4 == 3) {
    Serial.print(blockNumber);
    Serial.println(" 은 트레일러(trailer) 블록 임");
    return 2;
  }
  Serial.print(blockNumber);
  Serial.println(" 은 데이터 블록 임 ");
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed: ");
    return 3;
  }
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_Write() failed: ");
    return 4;
  }
  return 0;
}

// 블록 16바이트 읽기 (교재 11-3 원문 함수: 0 성공, 3 인증실패, 4 읽기실패)
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum =  blockNumber / 4;
  int trailerBlock = sectorNum * 4 + 3;
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3;
  }
  byte buffersize = 18;
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_read() failed: ");
    return 4;
  }
  return 0;
}
