/*
 * ==================================================================
 * 코드명   : CH11_03_StringWriteRead
 * 분류     : [수업] 교재 실험 11-3 기반
 * 구현 기능: 시리얼 1=블록 2에 "Welcome Arduino" 쓰기, 2=블록 2 지우기(0x00×16), 3=태그 정보 덤프.
 *            쓰기 전/후 블록을 읽어 ASCII 로 출력해 확인.
 * 장/주차  : 11장 SPI·RFID/NFC / 11주
 * 출처     : 교재 p.315~323 (실험 11-3, 스케치명 ESP8266_RC522_StringWriteRead), original_code/CH11/CH11-03_StringWriteRead_book.txt
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE Classic 1K 태그
 * 라이브러리: SPI(코어 내장), MFRC522 (GithubCommunity)
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "No line ending"(line ending 없음)
 * 입력 예시: 1  (전송 후 태그를 리더에 댐)
 * 예상 출력: 태그를 대주세요 !!!   데이터를 쓰기 전에 블록을 읽기 : (공백) / 2 은 데이터 블록 임 /
 *            데이터를 쓴 후 블록을 읽기 : Welcome Arduino / ---------------- Completion !!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → block 번호(트레일러 3,7,...,63 금지), 쓸 문자열(15자+NUL=16바이트)
 * 원본 대비: 원문 그대로(수정 없음). 기호 개수(=, -)는 교재 스캔 근사.
 *            ※ 교재 출력 캡처의 "태그 선택 됨" 은 이 코드에 없음(11-4 코드에 있음).
 *            ※ 문자열을 바꿀 때 16바이트보다 짧으면 memcpy 16 이 리터럴 범위를 넘어 읽음 → 정확히 15자로 맞추거나
 *              뒤를 공백으로 채울 것. writeBlock/readBlock 반환값은 확인하지 않음(원본).
 *            ※ 한 번 입력한 choice 는 유지되어 다음 태그에도 같은 기능이 적용됨.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN   15  // MFRC522 SS에 연결된 핀 번호 변수 정의  (D8, GPIO15)
int block = 2;       // 쓰고 읽으려는 블록 위치 번호 (트레일러 블록 3,7,11,...,63 은 쓰기 거부)
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
MFRC522::MIFARE_Key key; //MFRC522 클래스 내부에 정의된 구조체에 대한 인스턴스 생성

unsigned char blockContent[16]; // 블록 위치에 쓸 16 바이트를 저장하는 변수

//블록에 데이터를 쓰기 전, 쓴 후 읽어들여 저장하는 변수
// (18바이트 필요 16바이트 데이터+2바이트 CRC)
unsigned char readBlockData[18];
char choice; // 수행하고자 하는 기능 입력 값(1~3)

// 초기화, 메뉴 출력, 키(0xFF×6) 설정
void setup() {
  Serial.begin(115200);    // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();             // SPI 인터페이스 초기화
  mfrc522.PCD_Init();      // MFRC522 RFID 리더기 초기화
  Serial.println("===============================================");
  Serial.println("1. 태그 블록에 데이터 쓰기");
  Serial.println("2. 태그 블록 지우기");
  Serial.println("3. 태그 정보 시리얼 모니터에 출력");
  Serial.println("");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)");
  Serial.println("===============================================");

  // 읽기와 쓰기 기능을 수행하기 위한 보안 키로 6바이트가 0xFF로 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF; // keyByte는 MIFARE_Key struct에 정의되어 있음
  }
}

// 메뉴 입력 처리 → 태그 감지 → 쓰기/지우기/덤프
void loop() {
  if (Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read(); //수신 버퍼에서 1바이트 읽어오기

    // 블록 위치에 쓸 데이터
    if (choice == '1') memcpy(blockContent, "Welcome Arduino", sizeof(blockContent));
    // 블록 위치에 쓸 데이터(모두 지움)
    else if (choice == '2') memset(blockContent, 0, sizeof(blockContent));
    else if (choice == '3') ;
    else return ;

    Serial.print("\n태그를 대주세요 !!!   "); // 문자열 출력
  }

  if ( ! mfrc522.PICC_IsNewCardPresent()) { // 새로운 태그가 감지되었는지 확인
    return ; // 새로운 카드가 아니면 loop 함수의 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  // 1을 리턴하면 (읽으면) RFID 카드의 UID와 SAK을 읽어 mfrc522.uid 구조체에 저장
  if ( ! mfrc522.PICC_ReadCardSerial()) { // PICC의 UID와 SAK을 읽을 수 있는지 확인
    return ; // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  if (choice == '3') {
    // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return; // loop 함수의 시작으로 돌아감
  }

  Serial.print("데이터를 쓰기 전에 블록을 읽기 : ");
  blockDataDisplay();

  writeBlock(block, blockContent); // 블록 위치에 16 바이트를 쓰는 함수 호출

  Serial.print("데이터를 쓴 후 블록을 읽기 : ");
  blockDataDisplay(); // 블록을 되읽기

  mfrc522.PICC_HaltA(); // 읽기 중단
  mfrc522.PCD_StopCrypto1(); // PCD가 인증된 상태에서 나감
  Serial.println("---------------- Completion !!"); // 문자열 출력
}

// 블록에 16바이트 쓰기 (0 성공, 2 트레일러, 3 인증실패, 4 쓰기실패)
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int  sectorNum =  blockNumber / 4;  // 블록에 대한 섹터 번호
  int  trailerBlock = sectorNum * 4 + 3; // 블록에 대한 트레일러 블록 위치
  if (blockNumber % 4 == 3) {  // 블록이 트레일러 블록 인지 확인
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
    return 3; // return "3" as error message
  }

  // 해당 블록 위치에 데이터 쓰기
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) {  //데이터 쓰기에 성공하였는지 확인
    Serial.print("MIFARE_Write() failed: ");
    return 4; // return "4" as error message
  }
  return 0;
}

// 블록을 읽어 16바이트를 ASCII 로 출력
void blockDataDisplay() {
  readBlock(block, readBlockData);  // 블록을 읽기
  for (int j = 0 ; j < 16 ; j++) {  // 블록 내용을 시리얼 모니터에 출력
    Serial.write(readBlockData[j]); // 시리얼 모니터에 각 바이트를 ASCII로 출력
  }
  Serial.println("");
}

// 블록 16바이트 읽기 (0 성공, 3 인증실패, 4 읽기실패)
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum =  blockNumber / 4; // 블록에 대한 섹터 번호
  int trailerBlock = sectorNum * 4 + 3; // 블록에 대한 트레일러 블록 위치

  // 블록 읽기를 위해 인증 수행
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3; //return "3" as error message
  }

  // 해당 블록 위치에서 데이터 읽기
  byte buffersize = 18; // 읽기 버퍼 크기를 저장하는 변수 선언
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) { //데이터 읽기에 성공하였는지 확인
    Serial.print("MIFARE_read() failed: ");
    return 4; //return "4" as error message
  }
  return 0;
}
