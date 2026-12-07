// ============================================================
// CH11 / 패턴 C — 한 번만 블록 쓰고 다시 읽기
// [키워드] NFC, 문자열 저장, 읽기 확인
// [동작] 태그 → 인증 → 쓰기 → 읽기 → 비교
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
// GLOBAL: SS_PIN, RST_PIN, TARGET_BLOCK, myString, key, done
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); SPI.begin(); mfrc522.PCD_Init()
// LOOP: 태그 → 인증 → 쓰기 → 읽기 → 비교 (해당 조건문과 처리 부분 복사).
// [수정] TARGET_BLOCK/myString 수정. done 리셋 여부 선택.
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
#define TARGET_BLOCK 2         // 블록 번호 (트레일러 3,7,... 금지)
String myString = "IoT Exam!"; // 최대 15자
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;
bool done = false;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
  Serial.println("쓰기→읽기 확인 준비. 카드를 갖다 대세요.");
}


// ===== [5. LOOP] =====
void loop() {
  if (done) return;
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  // UID 출력
  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX); Serial.print(" ");
  }
  Serial.println();

  // --- 쓰기 ---
  byte dataBlock[16];
  memset(dataBlock, 0, 16);
  int len = myString.length();
  if (len > 15) len = 15;
  for (int i = 0; i < len; i++) dataBlock[i] = (byte)myString.charAt(i);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, TARGET_BLOCK, &key, &(mfrc522.uid));
  if (status == MFRC522::STATUS_OK) {
    status = mfrc522.MIFARE_Write(TARGET_BLOCK, dataBlock, 16);
    if (status == MFRC522::STATUS_OK) {
      Serial.println("쓰기 성공: " + myString);
    } else {
      Serial.print("쓰기 실패: ");
      Serial.println(mfrc522.GetStatusCodeName(status));
    }
  } else {
    Serial.print("인증 실패(쓰기): ");
    Serial.println(mfrc522.GetStatusCodeName(status));
  }

  // --- 읽기 ---
  byte buffer[18];
  byte size = sizeof(buffer);
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, TARGET_BLOCK, &key, &(mfrc522.uid));
  if (status == MFRC522::STATUS_OK) {
    status = mfrc522.MIFARE_Read(TARGET_BLOCK, buffer, &size);
    if (status == MFRC522::STATUS_OK) {
      String result = "";
      for (byte i = 0; i < 16; i++) {
        if (buffer[i] == 0) break;
        result += (char)buffer[i];
      }
      Serial.println("읽기 확인: [" + result + "]");
      Serial.println(myString == result ? "→ 일치 ✓" : "→ 불일치 ✗");
    } else {
      Serial.print("읽기 실패: ");
      Serial.println(mfrc522.GetStatusCodeName(status));
    }
  } else {
    Serial.print("인증 실패(읽기): ");
    Serial.println(mfrc522.GetStatusCodeName(status));
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  done = true;  // 한 번만 실행
  Serial.println("완료. 리셋 후 다시 사용.");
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
#define TARGET_BLOCK 2         // 블록 번호 (트레일러 3,7,... 금지)
String myString = "IoT Exam!"; // 최대 15자
// ===== [수정 구간 끝] =====

MFRC522::MIFARE_Key key;
bool done = false;

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
  Serial.println("쓰기→읽기 확인 준비. 카드를 갖다 대세요.");
}

void loop() {
  if (done) return;
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  // UID 출력
  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX); Serial.print(" ");
  }
  Serial.println();

  // --- 쓰기 ---
  byte dataBlock[16];
  memset(dataBlock, 0, 16);
  int len = myString.length();
  if (len > 15) len = 15;
  for (int i = 0; i < len; i++) dataBlock[i] = (byte)myString.charAt(i);

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, TARGET_BLOCK, &key, &(mfrc522.uid));
  if (status == MFRC522::STATUS_OK) {
    status = mfrc522.MIFARE_Write(TARGET_BLOCK, dataBlock, 16);
    if (status == MFRC522::STATUS_OK) {
      Serial.println("쓰기 성공: " + myString);
    } else {
      Serial.print("쓰기 실패: ");
      Serial.println(mfrc522.GetStatusCodeName(status));
    }
  } else {
    Serial.print("인증 실패(쓰기): ");
    Serial.println(mfrc522.GetStatusCodeName(status));
  }

  // --- 읽기 ---
  byte buffer[18];
  byte size = sizeof(buffer);
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A, TARGET_BLOCK, &key, &(mfrc522.uid));
  if (status == MFRC522::STATUS_OK) {
    status = mfrc522.MIFARE_Read(TARGET_BLOCK, buffer, &size);
    if (status == MFRC522::STATUS_OK) {
      String result = "";
      for (byte i = 0; i < 16; i++) {
        if (buffer[i] == 0) break;
        result += (char)buffer[i];
      }
      Serial.println("읽기 확인: [" + result + "]");
      Serial.println(myString == result ? "→ 일치 ✓" : "→ 불일치 ✗");
    } else {
      Serial.print("읽기 실패: ");
      Serial.println(mfrc522.GetStatusCodeName(status));
    }
  } else {
    Serial.print("인증 실패(읽기): ");
    Serial.println(mfrc522.GetStatusCodeName(status));
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  done = true;  // 한 번만 실행
  Serial.println("완료. 리셋 후 다시 사용.");
}

*/
