// ============================================================
// CH11 / 패턴 D — 날짜/시간을 블록 62/61에 쓰거나 지움
// [키워드] NFC, NTP, 날짜, 시간, 덤프
// [동작] WiFi/NTP → 메뉴 → 태그 → 블록 조작
// [배선] RC522 SS D8 SCK D5 MOSI D7 MISO D6 RST D0, 3.3V/GND; AP/인터넷
// [물리적 배선 — RC522 RFID 모듈]
// 모듈 기판 핀 레이블 기준 (5V 절대 금지 — 3.3V 전용):
//   3.3V → 3.3V
//   RST  → D0(GPIO16)
//   GND  → GND
//   IRQ  → 연결 안 함
//   MISO → D6(GPIO12)
//   MOSI → D7(GPIO13)
//   SCK  → D5(GPIO14)
//   NSS  → D8(GPIO15)
// [공통] NFC_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "NFC_Common.h", <ESP8266WiFi.h>, <time.h>
// GLOBAL: SS_PIN, RST_PIN, ssid, password, GMTOffset, BLOCK_TIME, BLOCK_DATE, key, choice
// FUNCTION: setup_wifi, writeBlock, readBlock, printBlock
// SETUP: Serial.begin(115200); setup_wifi(); configTime(GMTOffset, 0, "pool.ntp.org"); SPI.begin(); mfrc522.PCD_Init()
// LOOP: WiFi/NTP → 메뉴 → 태그 → 블록 조작 (해당 조건문과 처리 부분 복사).
// [수정] 오프라인이면 시간 입력 방식으로 교체. 블록 번호/시간 형식 수정.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define SS_PIN 15 // [수정] D8
#define RST_PIN 16 // [수정] D0

// ===== [1. INCLUDE] =====
#include "NFC_Common.h"

#include <ESP8266WiFi.h>
#include <time.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const char* ssid     = "DICE_A411_01";  // WiFi SSID
const char* password = "";              // WiFi 비밀번호
const int   GMTOffset = 60 * 60 * 9;   // KST = UTC+9
const int   BLOCK_TIME = 61;
const int   BLOCK_DATE = 62;
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;
char choice = 0;


// ===== [3. FUNCTION] =====
void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi 연결 중");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결: " + WiFi.localIP().toString());
}

// 블록 쓰기 (트레일러 블록 자동 계산)
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  if (blockNumber % 4 == 3) { Serial.println(String(blockNumber) + ": 트레일러 블록 쓰기 불가"); return 2; }
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) { Serial.println("인증 실패(쓰기)"); return 3; }
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) { Serial.println("쓰기 실패"); return 4; }
  return 0;
}

// 블록 읽기
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) { Serial.println("인증 실패(읽기)"); return 3; }
  byte bufsize = 18;
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &bufsize);
  if (status != MFRC522::STATUS_OK) { Serial.println("읽기 실패"); return 4; }
  return 0;
}

// 블록 데이터 출력 (len 바이트만)
void printBlock(int blockNumber, int len) {
  unsigned char buf[18];
  if (readBlock(blockNumber, buf) == 0) {
    for (int i = 0; i < len; i++) {
      if (buf[i] == 0) Serial.print("[0]");
      else Serial.write(buf[i]);
    }
    Serial.println();
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  setup_wifi();
  configTime(GMTOffset, 0, "pool.ntp.org");
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  Serial.println("=========================================");
  Serial.println("1. 62번 날짜, 61번 시간 쓰기");
  Serial.println("2. 62번 날짜 지우기");
  Serial.println("3. 61번 시간 지우기");
  Serial.println("4. 태그 전체 덤프");
  Serial.println("==> 1~4 입력 후 태그 대기");
  Serial.println("=========================================");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    choice = Serial.read();
    if (choice < '1' || choice > '4') return;
    Serial.print("\n태그를 대주세요 !!! ");
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  if (choice == '4') {
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;
  }

  Serial.println("태그 감지됨");
  unsigned char buffer[18];
  memset(buffer, 0, 18);

  if (choice == '1') {
    time_t now = time(nullptr);
    struct tm* ti = localtime(&now);
    char dateStr[11], timeStr[9];
    strftime(dateStr, sizeof(dateStr), "%Y/%m/%d", ti);
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", ti);

    memcpy(buffer, dateStr, 10);
    writeBlock(BLOCK_DATE, buffer);
    Serial.print("날짜 → 블록 " + String(BLOCK_DATE) + ": ");
    printBlock(BLOCK_DATE, 10);

    memset(buffer, 0, 18);
    memcpy(buffer, timeStr, 8);
    writeBlock(BLOCK_TIME, buffer);
    Serial.print("시간 → 블록 " + String(BLOCK_TIME) + ": ");
    printBlock(BLOCK_TIME, 8);

  } else if (choice == '2') {
    readBlock(BLOCK_DATE, buffer);
    memset(buffer, 0, 10);
    writeBlock(BLOCK_DATE, buffer);
    Serial.print("블록 " + String(BLOCK_DATE) + " 지움: ");
    printBlock(BLOCK_DATE, 10);

  } else if (choice == '3') {
    readBlock(BLOCK_TIME, buffer);
    memset(buffer, 0, 8);
    writeBlock(BLOCK_TIME, buffer);
    Serial.print("블록 " + String(BLOCK_TIME) + " 지움: ");
    printBlock(BLOCK_TIME, 8);
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  Serial.println("----------------- 완료 !!");
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define SS_PIN 15 // [수정] D8
#define RST_PIN 16 // [수정] D0
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#ifndef SS_PIN
#define SS_PIN 15 // D8
#endif
#ifndef RST_PIN
#define RST_PIN 16 // D0
#endif
MFRC522 mfrc522(SS_PIN, RST_PIN);

#include <ESP8266WiFi.h>
#include <time.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "DICE_A411_01";  // WiFi SSID
const char* password = "";              // WiFi 비밀번호
const int   GMTOffset = 60 * 60 * 9;   // KST = UTC+9
const int   BLOCK_TIME = 61;
const int   BLOCK_DATE = 62;
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;
char choice = 0;

void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi 연결 중");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결: " + WiFi.localIP().toString());
}

// 블록 쓰기 (트레일러 블록 자동 계산)
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  if (blockNumber % 4 == 3) { Serial.println(String(blockNumber) + ": 트레일러 블록 쓰기 불가"); return 2; }
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) { Serial.println("인증 실패(쓰기)"); return 3; }
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) { Serial.println("쓰기 실패"); return 4; }
  return 0;
}

// 블록 읽기
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) { Serial.println("인증 실패(읽기)"); return 3; }
  byte bufsize = 18;
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &bufsize);
  if (status != MFRC522::STATUS_OK) { Serial.println("읽기 실패"); return 4; }
  return 0;
}

// 블록 데이터 출력 (len 바이트만)
void printBlock(int blockNumber, int len) {
  unsigned char buf[18];
  if (readBlock(blockNumber, buf) == 0) {
    for (int i = 0; i < len; i++) {
      if (buf[i] == 0) Serial.print("[0]");
      else Serial.write(buf[i]);
    }
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  configTime(GMTOffset, 0, "pool.ntp.org");
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  Serial.println("=========================================");
  Serial.println("1. 62번 날짜, 61번 시간 쓰기");
  Serial.println("2. 62번 날짜 지우기");
  Serial.println("3. 61번 시간 지우기");
  Serial.println("4. 태그 전체 덤프");
  Serial.println("==> 1~4 입력 후 태그 대기");
  Serial.println("=========================================");
}

void loop() {
  if (Serial.available()) {
    choice = Serial.read();
    if (choice < '1' || choice > '4') return;
    Serial.print("\n태그를 대주세요 !!! ");
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  if (choice == '4') {
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;
  }

  Serial.println("태그 감지됨");
  unsigned char buffer[18];
  memset(buffer, 0, 18);

  if (choice == '1') {
    time_t now = time(nullptr);
    struct tm* ti = localtime(&now);
    char dateStr[11], timeStr[9];
    strftime(dateStr, sizeof(dateStr), "%Y/%m/%d", ti);
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", ti);

    memcpy(buffer, dateStr, 10);
    writeBlock(BLOCK_DATE, buffer);
    Serial.print("날짜 → 블록 " + String(BLOCK_DATE) + ": ");
    printBlock(BLOCK_DATE, 10);

    memset(buffer, 0, 18);
    memcpy(buffer, timeStr, 8);
    writeBlock(BLOCK_TIME, buffer);
    Serial.print("시간 → 블록 " + String(BLOCK_TIME) + ": ");
    printBlock(BLOCK_TIME, 8);

  } else if (choice == '2') {
    readBlock(BLOCK_DATE, buffer);
    memset(buffer, 0, 10);
    writeBlock(BLOCK_DATE, buffer);
    Serial.print("블록 " + String(BLOCK_DATE) + " 지움: ");
    printBlock(BLOCK_DATE, 10);

  } else if (choice == '3') {
    readBlock(BLOCK_TIME, buffer);
    memset(buffer, 0, 8);
    writeBlock(BLOCK_TIME, buffer);
    Serial.print("블록 " + String(BLOCK_TIME) + " 지움: ");
    printBlock(BLOCK_TIME, 8);
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  Serial.println("----------------- 완료 !!");
}

*/
