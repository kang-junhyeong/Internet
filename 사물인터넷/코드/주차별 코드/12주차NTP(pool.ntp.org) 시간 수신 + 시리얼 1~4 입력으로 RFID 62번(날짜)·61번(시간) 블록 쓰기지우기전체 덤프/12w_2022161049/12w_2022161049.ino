#include <SPI.h>      // SPI 라이브러리 삽입
#include <MFRC522.h>  // RFID 리더 MFRC522 라이브러리 삽입
#include <ESP8266WiFi.h>
#include <time.h>

const char* ssid = "DICE_A411_01";
const char* password = "";

const char* NTP_server = "pool.ntp.org";

int GMTOffset = 60 * 60 * 9;
int daylightOffset = 0;
const String weekDays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

#define RST_PIN 16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN 15   // MFRC522 SS에 연결된 핀 번호 변수 정의 (D8, GPIO15)

MFRC522 mfrc522(SS_PIN, RST_PIN);  // MFRC522 객체 생성
MFRC522::MIFARE_Key key;           // MFRC522 클래스 내부에 정의된 구조체에 대한 인스턴스 생성

const int BLOCK_TIME = 61;
const int BLOCK_DATE = 62;
unsigned char blockContent[16];  // 블록 위치에 쓸 16 바이트를 저장하는 변수

// 블록에 데이터를 쓰기 전, 쓴 후 읽어들여 저장하는 변수
// (18바이트 필요: 16바이트 데이터 + 2바이트 CRC)
unsigned char readBlockData[18];
char choice;                   // 수행하고자 하는 기능 입력 값(1~3)
unsigned int rfidNumData = 0;  // rfid 태그에 쓰거나 읽은 값을 저장하는 변수 정의

void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}


void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  setup_wifi();
  configTime(GMTOffset, daylightOffset, NTP_server);
  SPI.begin();         // SPI 인터페이스 초기화
  mfrc522.PCD_Init();  // MFRC522 RFID 리더기 초기화

  Serial.println("=========================================");
  Serial.println("1. 62번 날짜, 61번 시간");
  Serial.println("2. 62번 지우기");
  Serial.println("3. 61번 지우기");
  Serial.println("4. 태그 정보 시리얼 모니터에 출력");
  Serial.println("");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~4)");
  Serial.println("=========================================");

  // 읽기와 쓰기 기능을 수행하기 위한 보안 키로 6바이트가 0xFF로 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;  // keyByte는 MIFARE_Key struct에 정의되어 있음
  }
}

void loop() {
  if (Serial.available()) {  // 수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read();  // 수신 버퍼에서 1바이트 읽어오기
    if (choice != '1' && choice != '2' && choice != '3' && choice != '4') return;

    Serial.print("\n태그를 대주세요 !!! ");
  }

  // 새로운 태그가 감지되었는지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;  // 새로운 카드가 아니면 loop 함수의 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;  // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  if (choice == '4') {
    // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;  // loop 함수의 시작으로 돌아감
  }

  Serial.println("태그 선택 됨");  // 문자열 출력
  unsigned char buffer[18];
  if (choice == '1') {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);

    char dateStr[11];
    char timeStr[9];
    strftime(dateStr, sizeof(dateStr), "%Y/%m/%d", timeinfo);
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", timeinfo);

    readBlock(BLOCK_DATE, buffer);
    memcpy(buffer, dateStr, 10);;
    writeBlock(BLOCK_DATE, buffer);

    readBlock(BLOCK_TIME, buffer);
    memcpy(buffer, timeStr, 8);
    writeBlock(BLOCK_TIME, buffer);

    Serial.println("쓰기 결과");
    Serial.print("날짜: ");
    blockDataDisplay_4Byte(BLOCK_DATE, 10);
    Serial.print("시간: ");
    blockDataDisplay_4Byte(BLOCK_TIME, 8);
  }
  else if (choice == '2') {
    readBlock(BLOCK_DATE, buffer);
    memset(buffer, 0, 10);
    writeBlock(BLOCK_DATE, buffer);

    Serial.print("62번 지움: ");
    blockDataDisplay_4Byte(BLOCK_DATE, 10);
  }
  else if (choice == '3') {
    readBlock(BLOCK_TIME, buffer);
    memset(buffer, 0, 8);
    writeBlock(BLOCK_TIME, buffer);

    Serial.print("61번 지움: ");
    blockDataDisplay_4Byte(BLOCK_TIME, 8);
  }

  mfrc522.PICC_HaltA();                               // 읽기 중단
  mfrc522.PCD_StopCrypto1();                          // PCD가 인증된 상태에서 나감
  Serial.println("----------------- Completion !!");  // 문자열 출력
}


// 블록 쓰기 함수
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;       // 블록에 대한 섹터 번호
  int trailerBlock = sectorNum * 4 + 3;  // 블록에 대한 트레일러 블록 위치

  if (blockNumber % 4 == 3) {  // 블록이 트레일러 블록인지 확인
    Serial.print(blockNumber);
    Serial.println(" 은 트레일러(trailer) 블록 임");
    return 2;
  }

  // 블록 쓰기를 위해 인증 수행
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {  // 인증에 성공하였는지 확인
    Serial.print("PCD_Authenticate() failed: ");
    return 3;  // return "3" as error message
  }

  // 해당 블록 위치에 데이터 쓰기
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) {  // 데이터 쓰기에 성공하였는지 확인
    Serial.print("MIFARE_Write() failed: ");
    return 4;  // return "4" as error message
  }

  return 0;
}

// 하위 4바이트 데이터 출력 함수
void blockDataDisplay_4Byte(int blockNumber, int len) {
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

// 블록 읽기 함수
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;       // 블록에 대한 섹터 번호
  int trailerBlock = sectorNum * 4 + 3;  // 블록에 대한 트레일러 블록 위치

  // 블록 읽기를 위해 인증 수행
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {  // 인증에 성공하였는지 확인
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3;  // return "3" as error message
  }

  // 해당 블록 위치에서 데이터 읽기
  byte buffersize = 18;  // 읽기 버퍼 크기를 저장하는 변수 선언
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) {  // 데이터 읽기에 성공하였는지 확인
    Serial.print("MIFARE_read() failed: ");
    return 4;  // return "4" as error message
  }

  return 0;
}