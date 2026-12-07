#include <SPI.h>
#include <MFRC522.h>

#define RST_PIN 16  // D0
#define SS_PIN  15  // D8
MFRC522 mfrc522(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

const int TARGET_BLOCK = 62;  // ★ 쓸 블록 번호 (4의 배수+3 트레일러 블록 제외) ★
unsigned char buffer[18];

int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  if (blockNumber % 4 == 3) return 2;
  if (mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid)) != MFRC522::STATUS_OK) return 3;
  if (mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16) != MFRC522::STATUS_OK) return 4;
  return 0;
}

int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int trailerBlock = (blockNumber / 4) * 4 + 3;
  if (mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid)) != MFRC522::STATUS_OK) return 3;
  byte size = 18;
  if (mfrc522.MIFARE_Read(blockNumber, arrayAddress, &size) != MFRC522::STATUS_OK) return 4;
  return 0;
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
  Serial.println("RFID Ready! 태그를 대주세요.");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  // 1) 블록 쓰기 예시 (16바이트 버퍼)
  // memset(buffer, 0, 16);
  // memcpy(buffer, "2026/12/07", 10);
  // writeBlock(TARGET_BLOCK, buffer);

  // 2) 블록 읽기 예시
  if (readBlock(TARGET_BLOCK, buffer) == 0) {
    for (int i = 0; i < 16; i++) Serial.write(buffer[i]);
    Serial.println();
  }

  // 3) 전체 덤프 시: mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}