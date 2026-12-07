// ============================================================
// CH11 / 패턴 B — UID 비교하여 허용/거부 출력
// [키워드] UID, 허가 카드, 출입
// [동작] 태그 → UID 읽기 → 비교 → 출력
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
// GLOBAL: SS_PIN, RST_PIN, allowedUID
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); SPI.begin(); mfrc522.PCD_Init()
// LOOP: 태그 → UID 읽기 → 비교 → 출력 (해당 조건문과 처리 부분 복사).
// [수정] allowedUID를 실제 카드 값으로 교체, 길이 비교 고려.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define SS_PIN 15 // [수정] D8
#define RST_PIN 16 // [수정] D0

// ===== [1. INCLUDE] =====
#include "NFC_Common.h"


// ===== [시험 수정 구간] =====
// 허용된 UID (4바이트). 실제 카드 UID로 교체.

// ===== [2. GLOBAL] =====
byte allowedUID[] = {0xDE, 0xAD, 0xBE, 0xEF};
// ===== [수정 구간 끝] =====



// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("UID 출력 준비. 카드를 갖다 대세요.");
}


// ===== [5. LOOP] =====
void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  // 특정 UID와 비교 (4바이트 memcmp)
  if (memcmp(mfrc522.uid.uidByte, allowedUID, 4) == 0) {
    Serial.println("→ 허가된 카드 ✓");
  } else {
    Serial.println("→ 거부된 카드 ✗");
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  delay(1000);  // 중복 감지 방지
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
// 허용된 UID (4바이트). 실제 카드 UID로 교체.
byte allowedUID[] = {0xDE, 0xAD, 0xBE, 0xEF};
// ===== [수정 구간 끝] =====


void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("UID 출력 준비. 카드를 갖다 대세요.");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  Serial.print("UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  // 특정 UID와 비교 (4바이트 memcmp)
  if (memcmp(mfrc522.uid.uidByte, allowedUID, 4) == 0) {
    Serial.println("→ 허가된 카드 ✓");
  } else {
    Serial.println("→ 거부된 카드 ✗");
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  delay(1000);  // 중복 감지 방지
}

*/
