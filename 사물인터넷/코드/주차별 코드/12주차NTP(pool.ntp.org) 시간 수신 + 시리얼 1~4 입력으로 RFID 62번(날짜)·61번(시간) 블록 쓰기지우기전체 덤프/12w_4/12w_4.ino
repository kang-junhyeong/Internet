#include <SPI.h>      // SPI 라이브러리 삽입
#include <MFRC522.h>  // RFID 리더 MFRC522 라이브러리 삽입

#define RST_PIN 16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN 15   // MFRC522 SS에 연결된 핀 번호 변수 정의 (D8, GPIO15)

MFRC522 mfrc522(SS_PIN, RST_PIN);  // MFRC522 객체 생성
MFRC522::MIFARE_Key key;           // MFRC522 클래스 내부에 정의된 구조체에 대한 인스턴스 생성

int block = 2;                   // 쓰고 읽으려는 블록 위치 번호
unsigned char blockContent[16];  // 블록 위치에 쓸 16 바이트를 저장하는 변수

// 블록에 데이터를 쓰기 전, 쓴 후 읽어들여 저장하는 변수
// (18바이트 필요: 16바이트 데이터 + 2바이트 CRC)
unsigned char readBlockData[18];
char choice;                   // 수행하고자 하는 기능 입력 값(1~3)
unsigned int rfidNumData = 0;  // rfid 태그에 쓰거나 읽은 값을 저장하는 변수 정의


void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();           // SPI 인터페이스 초기화
  mfrc522.PCD_Init();    // MFRC522 RFID 리더기 초기화

  Serial.println("=========================================");
  Serial.println("1. 태그 블록에 데이터 쓰기");
  Serial.println("2. 태그 블록 지우기");
  Serial.println("3. 태그 정보 시리얼 모니터에 출력");
  Serial.println("");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)");
  Serial.println("=========================================");

  // 읽기와 쓰기 기능을 수행하기 위한 보안 키로 6바이트가 0xFF로 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;  // keyByte는 MIFARE_Key struct에 정의되어 있음
  }
}

void loop() {
  if (Serial.available()) {  // 수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read();  // 수신 버퍼에서 1바이트 읽어오기
    if (choice != '1' && choice != '2' && choice != '3') return;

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

  if (choice == '3') {
    // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;  // loop 함수의 시작으로 돌아감
  }

  Serial.println("태그 선택 됨");  // 문자열 출력

  Serial.print("데이터를 쓰기 전에 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData);  // 블록 읽기
  BlockTorfidNumData();             // 하위 4 바이트(int)에 해당하는 정수 값 결정하는 함수 호출
  blockDataDisplay_4Byte();

  if (choice == '1') {
    rfidNumData += 100;  // 100 증가
  } else if (choice == '2') {
    rfidNumData = 0;  // 0으로 초기화
  }

  rfidNumDataToBlock();              // 정수값을 하위 4바이트에 저장하는 함수 호출
  writeBlock(block, readBlockData);  // 블록 위치에 16바이트를 쓰는 함수 호출

  Serial.print("데이터를 쓴 후 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData);  // 블록을 되읽기
  blockDataDisplay_4Byte();

  mfrc522.PICC_HaltA();                               // 읽기 중단
  mfrc522.PCD_StopCrypto1();                          // PCD가 인증된 상태에서 나감
  Serial.println("----------------- Completion !!");  // 문자열 출력
}

// 정수 데이터를 4바이트 배열(readBlockData의 하위 인덱스 12~15)로 분할 저장
void rfidNumDataToBlock(void) {
  unsigned int copyrfidNumData = rfidNumData;

  for (int i = 0; i < 4; i++) {                              // 4번 반복
    readBlockData[15 - i] = (byte)(copyrfidNumData & 0xFF);  // 4바이트의 각 값을 결정
    copyrfidNumData >>= 8;                                   // 다음 바이트를 위해 우측으로 8번 쉬프트
  }
}

// 4바이트 배열 데이터를 정수(int) 값으로 복원
void BlockTorfidNumData(void) {
  unsigned int num = 0;

  for (int i = 0; i < 4; i++) {                        // 4번 반복 (int에 해당하는 4바이트)
    num += readBlockData[15 - i] * (0x01 << (8 * i));  // 4바이트에 해당하는 정수값 결정
  }
  rfidNumData = num;  // 정수 값을 rfidNumData에 저장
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

  Serial.print(blockNumber);
  Serial.println(" 은 데이터 블록 임 ");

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
void blockDataDisplay_4Byte() {
  for (int j = 3; j >= 0; j--) {  // 블록 내용을 시리얼 모니터에 출력
    Serial.print(readBlockData[15 - j]);
    Serial.print(" ");
  }
  Serial.println(" => " + (String)rfidNumData);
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