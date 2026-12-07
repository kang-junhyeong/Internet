// ============================================================
// CH11 / 패턴 A — 카드 태그 및 1~3 메뉴로 블록 조작
// [키워드] NFC, RFID, UID, 읽기/쓰기/지우기
// [동작] 초기화 → 메뉴/태그 확인 → 인증 → 읽기/쓰기
// [배선] RC522 SS D8 SCK D5 MOSI D7 MISO D6 RST D0, 3.3V/GND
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
// [구성] INCLUDE: "NFC_Common.h"
// GLOBAL: SS_PIN, RST_PIN, WRITE_BLOCK, writeData, key
// FUNCTION: writeBlock, readBlock, printUID
// SETUP: Serial.begin(115200); SPI.begin(); mfrc522.PCD_Init()
// LOOP: 초기화 → 메뉴/태그 확인 → 인증 → 읽기/쓰기 (해당 조건문과 처리 부분 복사).
// [수정] 블록/문자열 수정. 블록0 및 트레일러 쓰기 금지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define SS_PIN 15 // [수정] D8
#define RST_PIN 16 // [수정] D0

// ===== [1. INCLUDE] =====
#include "NFC_Common.h"


// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define WRITE_BLOCK 2        // 쓸 블록 번호 (트레일러 3,7,... 금지)
String writeData = "Hello NodeMCU!";  // 최대 15자 (16바이트, 마지막은 \0)
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;

// 블록에 String 쓰기 (16바이트 맞춤)

// ===== [3. FUNCTION] =====
bool writeBlock(byte blockNum, String data) {
  byte dataBlock[16];
  memset(dataBlock, 0, 16);                 // 0으로 초기화
  int len = data.length();
  if (len > 15) len = 15;                   // 최대 15자 (마지막 \0 보존)
  for (int i = 0; i < len; i++) dataBlock[i] = (byte)data.charAt(i);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("인증 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return false;
  }
  status = mfrc522.MIFARE_Write(blockNum, dataBlock, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("쓰기 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return false;
  }
  Serial.println("블록 " + String(blockNum) + " 쓰기 성공: " + data);
  return true;
}

// 블록 읽기 → 문자열 반환
String readBlock(byte blockNum) {
  byte buffer[18];
  byte size = sizeof(buffer);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("인증 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return "";
  }
  status = mfrc522.MIFARE_Read(blockNum, buffer, &size);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("읽기 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return "";
  }
  String result = "";
  for (byte i = 0; i < 16; i++) {
    if (buffer[i] == 0) break;
    result += (char)buffer[i];
  }
  return result;
}

// UID 출력 함수
void printUID() {
  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();

  // 기본 키 설정 (0xFF × 6)
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  Serial.println("RC522 초기화 완료. 카드를 갖다 대세요.");
  Serial.println("메뉴: 1=쓰기  2=지우기  3=읽기");
}


// ===== [5. LOOP] =====
void loop() {
  // 메뉴 처리
  if (Serial.available()) {
    char choice = Serial.read();
    while (Serial.available()) Serial.read();  // 버퍼 비우기

    if (choice == '1') {
      Serial.println("쓰기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          writeBlock(WRITE_BLOCK, writeData);
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");

    } else if (choice == '2') {
      Serial.println("지우기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          writeBlock(WRITE_BLOCK, "");   // 빈 문자열 → 0으로 채움
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");

    } else if (choice == '3') {
      Serial.println("읽기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          String data = readBlock(WRITE_BLOCK);
          Serial.println("블록 " + String(WRITE_BLOCK) + " 데이터: [" + data + "]");
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");
    }
    return;
  }

  // 카드 감지 → UID 출력
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  printUID();
  Serial.println("메뉴: 1=쓰기  2=지우기  3=읽기");

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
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


// ===== [시험 수정 구간] =====
#define WRITE_BLOCK 2        // 쓸 블록 번호 (트레일러 3,7,... 금지)
String writeData = "Hello NodeMCU!";  // 최대 15자 (16바이트, 마지막은 \0)
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;

// 블록에 String 쓰기 (16바이트 맞춤)
bool writeBlock(byte blockNum, String data) {
  byte dataBlock[16];
  memset(dataBlock, 0, 16);                 // 0으로 초기화
  int len = data.length();
  if (len > 15) len = 15;                   // 최대 15자 (마지막 \0 보존)
  for (int i = 0; i < len; i++) dataBlock[i] = (byte)data.charAt(i);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("인증 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return false;
  }
  status = mfrc522.MIFARE_Write(blockNum, dataBlock, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("쓰기 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return false;
  }
  Serial.println("블록 " + String(blockNum) + " 쓰기 성공: " + data);
  return true;
}

// 블록 읽기 → 문자열 반환
String readBlock(byte blockNum) {
  byte buffer[18];
  byte size = sizeof(buffer);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("인증 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return "";
  }
  status = mfrc522.MIFARE_Read(blockNum, buffer, &size);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("읽기 실패: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    return "";
  }
  String result = "";
  for (byte i = 0; i < 16; i++) {
    if (buffer[i] == 0) break;
    result += (char)buffer[i];
  }
  return result;
}

// UID 출력 함수
void printUID() {
  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();

  // 기본 키 설정 (0xFF × 6)
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  Serial.println("RC522 초기화 완료. 카드를 갖다 대세요.");
  Serial.println("메뉴: 1=쓰기  2=지우기  3=읽기");
}

void loop() {
  // 메뉴 처리
  if (Serial.available()) {
    char choice = Serial.read();
    while (Serial.available()) Serial.read();  // 버퍼 비우기

    if (choice == '1') {
      Serial.println("쓰기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          writeBlock(WRITE_BLOCK, writeData);
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");

    } else if (choice == '2') {
      Serial.println("지우기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          writeBlock(WRITE_BLOCK, "");   // 빈 문자열 → 0으로 채움
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");

    } else if (choice == '3') {
      Serial.println("읽기 모드: 카드를 갖다 대세요...");
      unsigned long t = millis();
      while (millis() - t < 5000) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
          printUID();
          String data = readBlock(WRITE_BLOCK);
          Serial.println("블록 " + String(WRITE_BLOCK) + " 데이터: [" + data + "]");
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
          return;
        }
      }
      Serial.println("타임아웃: 카드 없음");
    }
    return;
  }

  // 카드 감지 → UID 출력
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  printUID();
  Serial.println("메뉴: 1=쓰기  2=지우기  3=읽기");

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

*/
