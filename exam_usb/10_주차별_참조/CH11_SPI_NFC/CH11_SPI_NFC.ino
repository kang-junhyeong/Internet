// ==============================================================
// [CH11 기능 구성표]
// ┌──────────┬────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                           │ 분리파일     │
// ├──────────┼────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ UID 읽기 + 블록 R/W 메뉴 (1=쓰기 2=지우기)   │ 없음         │
// │ 패턴 B   │ UID만 읽어 HEX 출력 + 허가카드 비교           │ 없음         │
// │ 패턴 C   │ 태그 블록 String 쓰기 → 바로 읽어 확인        │ 없음         │
// │ 패턴 D   │ NTP 시간 → RFID 블록 쓰기/지우기/덤프 (인터넷)│ 없음         │
// └──────────┴────────────────────────────────────────────────┴──────────────┘
// 시험 전략: UID 읽기+쓰기 → 패턴 A  / UID 비교(출입제어) → 패턴 B
// [주의] LoRa(D5/D6)와 SPI(D5/D6) 핀 충돌 → 동시 사용 불가
// ==============================================================

// CH11_SPI_NFC.ino — RC522 NFC/RFID SPI 패턴 참조 (11장)
// 패턴 A~C: 코드 검토 완료 / 실제 하드웨어 검증 필요
// 패턴 D [추가]: 12주차 과제 기반 — NTP 시간 → RFID 블록 쓰기/지우기/덤프 / 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ RC522 SPI 배선:
//     RC522 SDA(SS) → D8  (GPIO15)  ← 핀 충돌 없음
//     RC522 SCK     → D5  (GPIO14)  ※ LoRa TxPin과 동일!
//     RC522 MOSI    → D7  (GPIO13)  ※ LoRa와 동일!
//     RC522 MISO    → D6  (GPIO12)  ※ LoRa와 동일!
//     RC522 RST     → D0  (GPIO16)
//     RC522 3.3V    → 3.3V (5V 금지)
//     RC522 GND     → GND
//     ※ LoRa(D5/D6/D7)와 핀 충돌 → LoRa+NFC 동시 사용 불가
//        동시 사용 시 LoRa를 D3/D4로 이동하거나 SS로 구분 필요
//
// ─ 라이브러리: #include <SPI.h>  #include <MFRC522.h>
//     → MFRC522 라이브러리 (GitHub: miguelbalboa/rfid)
//
// ─ MIFARE Classic 1K 메모리 구조:
//     16 섹터 × 4 블록 × 16 바이트 = 1 KB
//     블록 번호: 0~63
//     트레일러 블록(보안키 저장): 블록 3, 7, 11, ..., 63 → 쓰기 금지!
//     블록 0: UID·제조사 정보 → 쓰기 금지!
//     읽기/쓰기 가능 블록 예: 1, 2, 4, 5, 6, 8, ...
//
// ─ 기본 키 (default):
//     for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
//
// ─ 읽기 버퍼: 18바이트 필요 (16바이트 데이터 + 2바이트 CRC)
//     byte buffer[18]; byte size = sizeof(buffer);
//
// ─ UID 읽기:
//     mfrc522.uid.size    → UID 바이트 수 (보통 4)
//     mfrc522.uid.uidByte[i] → 각 바이트
//     UID HEX 출력: if (uidByte[i] < 0x10) print("0"); print(uidByte[i], HEX);
//
// ─ 주요 함수:
//     mfrc522.PICC_IsNewCardPresent()          → 새 카드 감지 여부
//     mfrc522.PICC_ReadCardSerial()            → UID 읽기
//     mfrc522.PCD_Authenticate(PICC_CMD_MF_AUTH_KEY_A, block, &key, &uid) → 인증
//     mfrc522.MIFARE_Read(block, buffer, &size)  → 블록 읽기
//     mfrc522.MIFARE_Write(block, data, 16)      → 블록 쓰기 (반드시 16바이트)
//     mfrc522.PICC_HaltA()                       → 카드 정지
//     mfrc522.PCD_StopCrypto1()                  → 암호화 종료
//
// ─ 쓰기: 데이터를 16바이트 배열에 맞추고 나머지는 0x00으로 채움
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D0=16, D5=14, D6=12, D7=13, D8=15
// =====================================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: UID 읽기 + 블록 R/W 메뉴 (1=쓰기, 2=지우기, 3=읽기)
//       카드 감지 시 UID 출력, 모니터 입력으로 블록 조작
// 부품: RC522  SS=D8(GPIO15) RST=D0(GPIO16)
// 시리얼: 115200 / 줄끝: 새 줄
// 인터넷 의존: 없음
// ================================================================

#include <SPI.h>
#include <MFRC522.h>

// ===== [시험 수정 구간] =====
#define SS_PIN  15   // D8 (GPIO15) — RC522 SDA/SS
#define RST_PIN 16   // D0 (GPIO16) — RC522 RST
#define WRITE_BLOCK 2        // 쓸 블록 번호 (트레일러 3,7,... 금지)
String writeData = "Hello NodeMCU!";  // 최대 15자 (16바이트, 마지막은 \0)
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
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


// ================================================================
// 패턴 B (비활성)
// 용도: UID만 읽어 HEX로 출력 + 등록된 카드 여부 비교
//       접근 제어(출입 허가) 시스템에 활용
// 부품: RC522  SS=D8(GPIO15) RST=D0(GPIO16)
// ================================================================
/*
#include <SPI.h>
#include <MFRC522.h>

// ===== [시험 수정 구간] =====
#define SS_PIN  15
#define RST_PIN 16
// 허용된 UID (4바이트). 실제 카드 UID로 교체.
byte allowedUID[] = {0xDE, 0xAD, 0xBE, 0xEF};
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);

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


// ================================================================
// 패턴 D (비활성) [12주차 과제 패턴]
// 용도: NTP 시간 수신 → RFID 블록에 날짜/시간 쓰기
//       메뉴 1: 현재 날짜 → 블록 62, 시간 → 블록 61
//       메뉴 2: 블록 62 (날짜) 지우기
//       메뉴 3: 블록 61 (시간) 지우기
//       메뉴 4: 태그 전체 덤프 (Serial 출력)
// 부품: RC522  SS=D8(GPIO15) RST=D0(GPIO16)
// 시리얼: 115200 / 줄끝: 새 줄
// 인터넷 의존: 있음 (NTP: pool.ntp.org) — 시험장 WiFi 연결 시 사용 가능
// ─ 블록 61, 62: 15섹터 (블록 60~63) 중 데이터 블록
//   trailerBlock = (61/4)*4+3 = 63  → 인증 시 블록 63 사용
// ─ NTP: configTime(KST오프셋, 0, NTP서버) → localtime() → strftime()
// ─ 날짜 형식: "YYYY/MM/DD" (10자), 시간: "HH:MM:SS" (8자)
// ─ 블록 쓰기: 반드시 16바이트 배열, 나머지는 0x00으로 채움
// ================================================================
/*
#include <SPI.h>
#include <MFRC522.h>
#include <ESP8266WiFi.h>
#include <time.h>

// ===== [시험 수정 구간] =====
#define SS_PIN   15   // D8 (GPIO15) — RC522 SDA/SS
#define RST_PIN  16   // D0 (GPIO16) — RC522 RST
const char* ssid     = "DICE_A411_01";  // WiFi SSID
const char* password = "";              // WiFi 비밀번호
const int   GMTOffset = 60 * 60 * 9;   // KST = UTC+9
const int   BLOCK_TIME = 61;
const int   BLOCK_DATE = 62;
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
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


// ================================================================
// 패턴 C (비활성)
// 용도: 태그 블록에 String 쓰고 바로 읽어 확인 출력
//       블록 2에 15자 이하 문자열 저장
// 부품: RC522  SS=D8(GPIO15) RST=D0(GPIO16)
// ================================================================
/*
#include <SPI.h>
#include <MFRC522.h>

// ===== [시험 수정 구간] =====
#define SS_PIN   15
#define RST_PIN  16
#define TARGET_BLOCK 2         // 블록 번호 (트레일러 3,7,... 금지)
String myString = "IoT Exam!"; // 최대 15자
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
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
