/*
 * ==================================================================
 * 코드명   : T11_02_NFC_DateTime_Offline
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 11주(1) 인터넷 없는 버전 (NTP 대신 시리얼 입력 / millis 소프트 시계)
 * 구현 기능: 시리얼 1 = 블록 62 상위(앞) 10바이트에 날짜 "2026/11/10", 블록 61 상위 8바이트에 시간 "hh:mm:ss" 쓰기
 *                   2 = 블록 62 상위 10바이트 지우기(0x00)   3 = 블록 61 상위 8바이트 지우기(0x00)   4 = 태그 정보 덤프
 *            현재 시각은 내부 소프트웨어 시계(millis 기반)로 계산:
 *              ① 시작값 = 컴파일한 PC 시각(__DATE__/__TIME__, 업로드 직후면 거의 정확)
 *              ② 시리얼로 "2026/12/09 10:15:00" 을 보내면 그 시각으로 맞춤 (앞에 T 붙여도 됨: T2026/12/09 10:15:00)
 * 장/주차  : 11장 SPI·RFID/NFC / 과제 11주(1) (task/11.png)
 * 출처     : survey/TASKS.md 11.png("시험장은 인터넷 불가 → 시리얼 입력 또는 millis 가상 시계로 대체"),
 *            original_code/CH11/CH11-03_StringWriteRead_book.txt(writeBlock/readBlock),
 *            02_교재_강의_기본실습/CH11_SPI_NFC/_EXTRA_자체제작/CH11_X05 와 같은 로직
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE Classic 1K 태그/카드
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V3, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "No line ending"(과제 지시) — "새 줄" 이어도 동작 (0.2초 타임아웃)
 * 입력 예시: 2026/12/09 10:15:00   (시계 맞추기, 선택)  →  1  (태그를 댐)  →  4  (태그를 대서 확인)
 * 예상 출력: 시계 설정 완료 : 2026/12/09 10:15:00 / 태그를 대주세요 !!! / 태그 선택 됨 / 현재 시각 : 2026/12/09 10:15:07 /
 *            62 은 데이터 블록 임 / 블록 62 쓴 후 : 2026/12/09...... [32 30 32 36 2F 31 32 2F 30 39 00 ...] /
 *            블록 61 쓴 후 : 10:15:07........ [31 30 3A 31 35 3A 30 37 00 ...] / ---------------- Completion !!
 * 인터넷   : 불필요 (원 과제는 NTP 필요 → NTP 판은 T11_01, 인터넷 필요)
 * 수정할 곳: [시험 수정 구간] 검색 → DATE_BLOCK/TIME_BLOCK, 길이, 지우기 값(ERASE_BYTE)
 * 원본 대비: 해당 없음(자체 작성). "상위 N바이트" = 블록의 앞쪽 바이트 0~N-1 로 해석(11-4 의 "하위 4바이트"=12~15 와 대응).
 *            쓰기 시 블록을 먼저 읽고 앞 N바이트만 바꿔 나머지 바이트는 보존. 지우기 값은 슬라이드에 없음 → 0x00(11-3 과 동일).
 *            소프트 시계는 전원/리셋 시 컴파일 시각으로 돌아감 → 리셋 후에는 시리얼로 다시 맞출 것.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16       // D0
#define SS_PIN   15       // D8
int DATE_BLOCK = 62;      // 날짜를 쓸 블록 (섹터 15)
int TIME_BLOCK = 61;      // 시간을 쓸 블록 (섹터 15)
const int DATE_LEN = 10;  // "2026/11/10" 10바이트
const int TIME_LEN = 8;   // "hh:mm:ss" 8바이트
const byte ERASE_BYTE = 0x00; // 지울 때 채울 값 (공백으로 하려면 ' ')
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
MFRC522::MIFARE_Key key;          // 인증 키
unsigned char readBlockData[18];  // 블록 읽기 버퍼 (16 + CRC 2)
char choice = 0;                  // 기능 번호 '1'~'4'

// 소프트웨어 시계 (기준 날짜 + 기준 초 + 기준 millis)
int clkYear = 2026, clkMonth = 1, clkDay = 1;
long clkSec = 0;                 // 기준 시각의 0시부터 초
unsigned long clkMillis = 0;     // 기준을 잡은 millis()

// 해당 월의 날 수 (윤년 포함)
int daysInMonth(int y, int m) {
  if (m == 2) return ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : 28;
  if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
  return 31;
}

// 2자리 0 채움 문자열
String two(int v) {
  return (v < 10 ? "0" : "") + String(v);
}

// 현재 날짜 "YYYY/MM/DD" 와 시간 "hh:mm:ss" 계산
void getNow(String &dateStr, String &timeStr) {
  unsigned long elapsed = (millis() - clkMillis) / 1000;
  unsigned long total = clkSec + elapsed;
  int y = clkYear, m = clkMonth, d = clkDay;
  unsigned long days = total / 86400;          // 지난 날 수
  for (unsigned long i = 0; i < days; i++) {   // 날짜 넘김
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

// 컴파일 시각(__DATE__ "Dec  5 2026", __TIME__ "14:30:05")으로 시계 초기화
void setClockFromCompileTime() {
  String dt = __DATE__;
  String tm = __TIME__;
  String months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int mo = months.indexOf(dt.substring(0, 3)) / 3 + 1;
  int d = dt.substring(4, 6).toInt();   // " 5" → 5 (toInt 가 앞 공백 무시)
  int y = dt.substring(7, 11).toInt();
  setClock(y, mo, d, tm.substring(0, 2).toInt(), tm.substring(3, 5).toInt(), tm.substring(6, 8).toInt());
}

// "2026/11/10 14:30:00" 형식이면 시계를 맞추고 true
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

// 메뉴 출력
void printMenu() {
  Serial.println("===============================================");
  Serial.println("1. 날짜(블록 62 상위 10바이트) / 시간(블록 61 상위 8바이트) 쓰기");
  Serial.println("2. 블록 62 상위 10바이트 지우기");
  Serial.println("3. 블록 61 상위 8바이트 지우기");
  Serial.println("4. 태그 정보 시리얼 모니터에 출력");
  Serial.println("※ 시계 맞추기: 2026/12/09 10:15:00 형식으로 입력");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~4)");
  Serial.println("===============================================");
}

// 초기화
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(200); // No line ending 입력을 0.2초 후 처리
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF; // 기본 키 0xFF×6
  setClockFromCompileTime();
  printMenu();
  String ds, ts;
  getNow(ds, ts);
  Serial.println("현재 시각(컴파일 시각 기준) : " + ds + " " + ts);
}

// 시리얼 입력 처리 → 태그 감지 → 기능 수행
void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (trySetClock(in)) { // 시계 맞추기 입력
      String ds, ts;
      getNow(ds, ts);
      Serial.println("\n시계 설정 완료 : " + ds + " " + ts);
      return;
    }
    if (in.length() != 1 || in[0] < '1' || in[0] > '4') {
      if (in.length() > 0) Serial.println("\n입력 오류: 1~4 또는 2026/12/09 10:15:00");
      return;
    }
    choice = in[0];
    Serial.print("\n태그를 대주세요 !!!   ");
  }

  if (choice == 0) return;                        // 아직 기능 선택 전
  if (!mfrc522.PICC_IsNewCardPresent()) return;   // 새 태그 확인
  if (!mfrc522.PICC_ReadCardSerial()) return;     // UID 읽기
  Serial.println("태그 선택 됨");

  if (choice == '4') {
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid)); // 덤프 (내부에서 HaltA 수행)
    return;
  }

  if (choice == '1') {
    String ds, ts;
    getNow(ds, ts);
    Serial.println("현재 시각 : " + ds + " " + ts);
    writeTopBytes(DATE_BLOCK, ds, DATE_LEN);     // 날짜 → 블록 62
    writeTopBytes(TIME_BLOCK, ts, TIME_LEN);     // 시간 → 블록 61
  } else if (choice == '2') {
    eraseTopBytes(DATE_BLOCK, DATE_LEN);         // 블록 62 앞 10바이트 지우기
  } else if (choice == '3') {
    eraseTopBytes(TIME_BLOCK, TIME_LEN);         // 블록 61 앞 8바이트 지우기
  }

  mfrc522.PICC_HaltA();      // 읽기 중단
  mfrc522.PCD_StopCrypto1(); // 인증 상태 해제
  Serial.println("---------------- Completion !!");
}

// 블록 앞 len 바이트에 문자열 쓰기 (나머지 바이트 보존)
void writeTopBytes(int blockNumber, String text, int len) {
  Serial.print("블록 " + String(blockNumber) + " 쓰기 전 : ");
  blockDataDisplay(blockNumber);
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 쓰기 취소"); return; }
  for (int i = 0; i < len; i++) {
    readBlockData[i] = (i < (int)text.length()) ? (byte)text[i] : ERASE_BYTE;
  }
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return; }
  Serial.print("블록 " + String(blockNumber) + " 쓴 후 : ");
  blockDataDisplay(blockNumber);
}

// 블록 앞 len 바이트를 ERASE_BYTE 로 지우기 (나머지 바이트 보존)
void eraseTopBytes(int blockNumber, int len) {
  Serial.print("블록 " + String(blockNumber) + " 지우기 전 : ");
  blockDataDisplay(blockNumber);
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 지우기 취소"); return; }
  for (int i = 0; i < len; i++) readBlockData[i] = ERASE_BYTE;
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return; }
  Serial.print("블록 " + String(blockNumber) + " 지운 후 : ");
  blockDataDisplay(blockNumber);
}

// 블록을 읽어 ASCII(인쇄 불가 문자는 '.')와 HEX 로 출력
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
  int  sectorNum =  blockNumber / 4;     // 블록에 대한 섹터 번호
  int  trailerBlock = sectorNum * 4 + 3; // 블록에 대한 트레일러 블록 위치
  if (blockNumber % 4 == 3) {  // 블록이 트레일러 블록 인지 확인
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
  int sectorNum =  blockNumber / 4;     // 블록에 대한 섹터 번호
  int trailerBlock = sectorNum * 4 + 3; // 블록에 대한 트레일러 블록 위치

  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3;
  }
  byte buffersize = 18; // 읽기 버퍼 크기 (16 + CRC 2)
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_read() failed: ");
    return 4;
  }
  return 0;
}
