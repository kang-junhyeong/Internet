#include <SPI.h>      // SPI 라이브러리 삽입
#include <MFRC522.h>  // RFID 리더 MFRC522 라이브러리 삽입

#define RST_PIN 16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN 15   // MFRC522 SS에 연결된 핀 번호 변수 정의 (D8, GPIO15)

MFRC522 mfrc522(SS_PIN, RST_PIN);  // MFRC522 인스턴스 생성

void setup() {
  Serial.begin(115200);               // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();                        // SPI 인터페이스 초기화
  mfrc522.PCD_Init();                 // MFRC522 RFID 리더기 초기화
  mfrc522.PCD_DumpVersionToSerial();  // MFRC522 RFID 리더기 펌웨어 버전을 출력
  Serial.println(F("Scan PICC to see UID, SAK, type, and data blocks..."));
}

void loop() {
  // 새로운 태그가 감지되었는지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;  // 새로운 카드가 아니면 loop 함수의 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  // 1을 리턴하면 (읽으면) RFID 카드의 UID와 SAK을 읽어 mfrc522.uid 구조체에 저장
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;  // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력
  // PICC를 너무 일찍 제거하면 읽는 것을 중단하는 PICC_HaltA() 함수가 실행되고 Timeout 메시지 출력
  mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
}