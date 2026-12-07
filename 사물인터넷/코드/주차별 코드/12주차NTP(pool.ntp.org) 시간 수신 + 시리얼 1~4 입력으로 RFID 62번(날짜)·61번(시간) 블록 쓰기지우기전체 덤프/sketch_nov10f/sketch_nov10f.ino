#include <ESP8266WiFi.h>
#include <SPI.h>
#include <MFRC522.h>
#include <time.h>

#define RST_PIN 16 // D0 (GPIO16)
#define SS_PIN  15 // D8 (GPIO15)

// 사용 환경에 맞는 WiFi 정보 입력
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// NTP 서버 설정 (UTC+9: 9 * 3600초 = 32400)
const char* ntp_server = "pool.ntp.org";
const long  gmtOffset_sec = 32400;
const int   daylightOffset_sec = 0;

MFRC522 mfrc522(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

const int BLOCK_TIME = 61; // 섹터 15 데이터 블록 (시간: 상위 8바이트)
const int BLOCK_DATE = 62; // 섹터 15 데이터 블록 (날짜: 상위 10바이트)

char choice = 0;


void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();

  setup_wifi();

  // NTP 시간 동기화 시작
  configTime(gmtOffset_sec, daylightOffset_sec, ntp_server);
  Serial.print("NTP 시간 동기화 대기 중");
  time_t now = time(nullptr);
  while (now < 8 * 3600 * 2) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
  }
  Serial.println("\n시간 동기화 완료!");

  // MIFARE 기본 인증 키(0xFF) 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }

  Serial.println("=========================================");
  Serial.println("1. 62번 블록에 날짜, 61번 블록에 시간 쓰기");
  Serial.println("2. 62번 블록 상위 10바이트 지우기");
  Serial.println("3. 61번 블록 상위 8바이트 지우기");
  Serial.println("4. 태그 정보 시리얼 모니터에 출력");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~4)");
  Serial.println("=========================================");
}

void loop() {
  // 시리얼 모니터로부터 기능 선택 입력 (1 ~ 4)
  if (Serial.available()) {
    choice = Serial.read();
    if (choice < '1' || choice > '4') return;

    Serial.print("\n태그를 리더기에 대주세요 !!!\n");
  }

  // 카드 감지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // 4번: 태그 전체 정보 덤프 출력
  if (choice == '4') {
    Serial.println("\n--- 태그 상세 정보 출력 ---");
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    choice = 0; // 기능 처리 후 리셋
    return;
  }

  unsigned char buffer[18];

  // 1번: 62번 블록에 날짜(YYYY/MM/DD), 61번 블록에 시간(hh:mm:ss) 쓰기
  if (choice == '1') {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);

    char dateStr[11]; // "YYYY/MM/DD" (10바이트)
    char timeStr[9];  // "hh:mm:ss" (8바이트)
    strftime(dateStr, sizeof(dateStr), "%Y/%m/%d", timeinfo);
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", timeinfo);

    // [62번 블록 쓰기] 기존 블록 읽어 상위 10바이트만 교체
    readBlock(BLOCK_DATE, buffer);
    memcpy(buffer, dateStr, 10);
    writeBlock(BLOCK_DATE, buffer);

    // [61번 블록 쓰기] 기존 블록 읽어 상위 8바이트만 교체
    readBlock(BLOCK_TIME, buffer);
    memcpy(buffer, timeStr, 8);
    writeBlock(BLOCK_TIME, buffer);

    Serial.println("\n[쓰기 결과 확인]");
    Serial.print("62번 블록 날짜 (상위 10B): ");
    displayBlockAscii(BLOCK_DATE, 10);
    Serial.print("61번 블록 시간 (상위 8B): ");
    displayBlockAscii(BLOCK_TIME, 8);
  }
  // 2번: 62번 블록 상위 10바이트 0으로 지우기
  else if (choice == '2') {
    readBlock(BLOCK_DATE, buffer);
    memset(buffer, 0, 10); // 상위 10바이트 초기화
    writeBlock(BLOCK_DATE, buffer);

    Serial.print("\n62번 블록 상위 10바이트 지움 확인: ");
    displayBlockAscii(BLOCK_DATE, 10);
  }
  // 3번: 61번 블록 상위 8바이트 0으로 지우기
  else if (choice == '3') {
    readBlock(BLOCK_TIME, buffer);
    memset(buffer, 0, 8); // 상위 8바이트 초기화
    writeBlock(BLOCK_TIME, buffer);

    Serial.print("\n61번 블록 상위 8바이트 지움 확인: ");
    displayBlockAscii(BLOCK_TIME, 8);
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  Serial.println("----------------- Completion !!");
  choice = 0; // 작업 완료 후 명령 초기화
}

// WiFi 연결 함수
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
}

// 블록 쓰기 함수 (섹터 트레일러 인증 자동 계산)
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;
  int trailerBlock = sectorNum * 4 + 3;

  if (blockNumber % 4 == 3) {
    Serial.println("에러: 트레일러 블록은 덮어쓸 수 없습니다.");
    return 2;
  }

  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed: ");
    Serial.println(mfrc522.GetStatusCodeName((MFRC522::StatusCode)status));
    return 3;
  }

  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_Write() failed: ");
    Serial.println(mfrc522.GetStatusCodeName((MFRC522::StatusCode)status));
    return 4;
  }

  return 0;
}

// 블록 읽기 함수 (16바이트 데이터 + 2바이트 CRC 버퍼)
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;
  int trailerBlock = sectorNum * 4 + 3;

  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed (read): ");
    Serial.println(mfrc522.GetStatusCodeName((MFRC522::StatusCode)status));
    return 3;
  }

  byte buffersize = 18;
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_Read() failed: ");
    Serial.println(mfrc522.GetStatusCodeName((MFRC522::StatusCode)status));
    return 4;
  }

  return 0;
}

// 블록의 앞쪽 len 바이트를 읽어 시리얼 모니터에 출력
void displayBlockAscii(int blockNumber, int len) {
  unsigned char tempBuffer[18];
  if (readBlock(blockNumber, tempBuffer) == 0) {
    for (int i = 0; i < len; i++) {
      if (tempBuffer[i] == 0) {
        Serial.print("[0x00]");
      } else {
        Serial.write(tempBuffer[i]);
      }
    }
    Serial.println();
  }
}