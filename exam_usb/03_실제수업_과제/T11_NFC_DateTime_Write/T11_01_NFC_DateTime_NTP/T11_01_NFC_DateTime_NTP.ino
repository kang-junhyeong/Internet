/*
 * ==================================================================
 * 코드명   : T11_01_NFC_DateTime_NTP
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 11주(1) "태깅한 날짜와 시간을 태그에 쓰기" 원형(NTP 사용) 풀이
 * 구현 기능: 시리얼 1 = NTP 서버("pool.ntp.org") 시각으로 태그 블록 62 상위 10바이트에 날짜 "2026/11/10",
 *                       블록 61 상위 8바이트에 시간 "hh:mm:ss" 쓰기
 *                   2 = 블록 62 상위 10바이트 지우기   3 = 블록 61 상위 8바이트 지우기   4 = 태그 정보 덤프(PICC_DumpToSerial)
 *            쓰기/지우기 후 블록을 되읽어 ASCII + HEX 로 출력해 확인
 * 장/주차  : 11장 SPI·RFID/NFC (+2장 NTP) / 과제 11주(1) (task/11.png)
 * 출처     : survey/TASKS.md 11.png, original_code/CH02/CH02-05_NTP_Time_book.txt(configTime/time/localtime),
 *            original_code/CH11/CH11-03_StringWriteRead_book.txt(writeBlock/readBlock, Key A 인증), CH11-04(상위/하위 바이트 개념),
 *            02_교재_강의_기본실습/CH11_SPI_NFC/_EXTRA_자체제작/CH11_X06 과 같은 로직
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE Classic 1K 태그/카드
 * 라이브러리: ESP8266WiFi(코어 내장), time.h(코어 내장), SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V3, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "No line ending"(line ending 없음) — 과제 지시
 * 입력 예시: 1  (태그를 댐)  →  4  (태그를 대서 섹터 15 확인)  →  2 / 3 (지우기)
 * 예상 출력: NTP 시각 : 2026/11/10 14:30:05 / 62 은 데이터 블록 임 / 블록 62 쓴 후 : 2026/11/10......  [32 30 32 36 2F 31 31 2F 31 30 00 ...]
 *            블록 61 쓴 후 : 14:30:05........  [31 34 3A 33 30 3A 30 35 00 ...] / ---------------- Completion !!
 *            4 → 덤프의 Sector 15: 블록 62 = 32 30 32 36 2F ..., 블록 61 = 31 34 3A ...
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + NTP 서버). setup_wifi 는 20초 후 포기 → NTP 실패 시 1번 쓰기 취소.
 *            시험장에서는 T11_02_NFC_DateTime_Offline(시리얼 시각/소프트 시계) 사용.
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, NTP 서버, GMT 오프셋, 블록 번호(DATE_BLOCK/TIME_BLOCK), 길이, 지우기 값
 * 원본 대비: 해당 없음(자체 작성). "상위 N바이트" = 블록 앞쪽 0~N-1 바이트로 해석(교재 11-4 의 "하위 4바이트" = 12~15 와 대응),
 *            블록을 먼저 읽고 앞 N바이트만 바꿔 나머지 바이트 보존. 지우기 값은 슬라이드에 없음 → 0x00(교재 11-3 과 동일).
 *            블록 61·62 는 섹터 15(트레일러 63)의 데이터 블록 → Key A(FF×6) 로 트레일러 63 인증 후 쓰기.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <time.h>        // 시간 관련 함수
#include <SPI.h>         // SPI 라이브러리 삽입
#include <MFRC522.h>     // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";         // WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
const char* NTP_server = "pool.ntp.org"; // NTP 서버
int GMTOffset = 60 * 60 * 9;            // 한국 UTC+9
int daylightOffset = 0;                 // 서머타임 없음
#define RST_PIN  16       // D0
#define SS_PIN   15       // D8
int DATE_BLOCK = 62;      // 날짜 블록
int TIME_BLOCK = 61;      // 시간 블록
const int DATE_LEN = 10;  // "2026/11/10"
const int TIME_LEN = 8;   // "hh:mm:ss"
const byte ERASE_BYTE = 0x00; // 지우기 값
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
MFRC522::MIFARE_Key key;          // 인증 키
unsigned char readBlockData[18];  // 블록 읽기 버퍼
char choice = 0;                  // 기능 번호

// WiFi 접속 (최대 20초 대기)
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected, IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi 연결 실패 (인터넷 필요) — 1번 기능은 동작하지 않음");
  }
}

// NTP 시각을 날짜/시간 문자열로 얻기 (동기화 안 됐으면 false)
boolean getNtpTime(String &dateStr, String &timeStr) {
  time_t rawtime = time(nullptr);
  if (rawtime < 1600000000) return false;  // 2020년 이전 값 = 아직 동기화 안 됨
  struct tm *timeinfor = localtime(&rawtime);
  char buf[12];
  sprintf(buf, "%04d/%02d/%02d", timeinfor->tm_year + 1900, timeinfor->tm_mon + 1, timeinfor->tm_mday);
  dateStr = buf;
  sprintf(buf, "%02d:%02d:%02d", timeinfor->tm_hour, timeinfor->tm_min, timeinfor->tm_sec);
  timeStr = buf;
  return true;
}

// 메뉴 출력
void printMenu() {
  Serial.println("===============================================");
  Serial.println("1. NTP 날짜(블록 62 상위 10바이트) / 시간(블록 61 상위 8바이트) 쓰기");
  Serial.println("2. 블록 62 상위 10바이트 지우기");
  Serial.println("3. 블록 61 상위 8바이트 지우기");
  Serial.println("4. 태그 정보 시리얼 모니터에 출력");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~4)");
  Serial.println("===============================================");
}

// 초기화: RC522, 키, WiFi, NTP
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
  setup_wifi();
  configTime(GMTOffset, daylightOffset, NTP_server); // NTP 서버를 통한 시간 동기화
  printMenu();
}

// 메뉴 입력 → 태그 감지 → 기능 수행
void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c < '1' || c > '4') return;  // 줄바꿈 등 무시
    choice = c;
    Serial.print("\n태그를 대주세요 !!!   ");
  }

  if (choice == 0) return;
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  Serial.println("태그 선택 됨");

  if (choice == '4') {
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;
  }

  if (choice == '1') {
    String ds, ts;
    if (!getNtpTime(ds, ts)) {
      Serial.println("NTP 시각 없음(인터넷/WiFi 확인) → 쓰기 취소");
    } else {
      Serial.println("NTP 시각 : " + ds + " " + ts);
      writeTopBytes(DATE_BLOCK, ds, DATE_LEN);
      writeTopBytes(TIME_BLOCK, ts, TIME_LEN);
    }
  } else if (choice == '2') {
    eraseTopBytes(DATE_BLOCK, DATE_LEN);
  } else if (choice == '3') {
    eraseTopBytes(TIME_BLOCK, TIME_LEN);
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  Serial.println("---------------- Completion !!");
}

// 블록 앞 len 바이트에 문자열 쓰기 (나머지 보존)
void writeTopBytes(int blockNumber, String text, int len) {
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 쓰기 취소"); return; }
  for (int i = 0; i < len; i++) {
    readBlockData[i] = (i < (int)text.length()) ? (byte)text[i] : ERASE_BYTE;
  }
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return; }
  Serial.print("블록 " + String(blockNumber) + " 쓴 후 : ");
  blockDataDisplay(blockNumber);
}

// 블록 앞 len 바이트 지우기 (나머지 보존)
void eraseTopBytes(int blockNumber, int len) {
  if (readBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 읽기 실패, 지우기 취소"); return; }
  for (int i = 0; i < len; i++) readBlockData[i] = ERASE_BYTE;
  if (writeBlock(blockNumber, readBlockData) != 0) { Serial.println(" → 쓰기 실패"); return; }
  Serial.print("블록 " + String(blockNumber) + " 지운 후 : ");
  blockDataDisplay(blockNumber);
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

// 블록에 16바이트 쓰기 (교재 11-3 원문 함수)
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

// 블록 16바이트 읽기 (교재 11-3 원문 함수)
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
