#include <SPI.h>      // SPI 라이브러리 삽입
#include <MFRC522.h>  // RFID 리더 MFRC522 라이브러리 삽입

#define RST_PIN 16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN 15   // MFRC522 SS에 연결된 핀 번호 변수 정의 (D8, GPIO15)

MFRC522 mfrc522(SS_PIN, RST_PIN);  // MFRC522 객체 생성

String myTag = "";           // 등록할 UID를 저장하는 변수
boolean successReg = false;  // 등록 성공 여부를 저장하는 변수

boolean myTagRegister(void);  // 함수 프로토타입 선언

void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();           // SPI 인터페이스 초기화
  mfrc522.PCD_Init();    // MFRC522 RFID 리더기 초기화

  Serial.println();
  Serial.println("Tag Registration is necessary !!!");  // 문자열 출력

  // 마스터 태그가 등록될 때까지 반복
  while (!successReg) {
    successReg = myTagRegister();  // UID 등록 함수 호출
  }

  successReg = false;                           // 등록 성공 여부 초기화
  Serial.println("registered Tag : " + myTag);  // 등록된 태그 UID 출력
}

// 태그 등록 함수
boolean myTagRegister(void) {
  // 새로운 태그가 감지되었는지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return false;  // 새로운 카드가 아니면 false 반환
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  if (!mfrc522.PICC_ReadCardSerial()) {
    return false;  // 읽을 수 없으면 false 반환 (원본 오탈자 수정)
  }

  // 4바이트의 UID를 읽어 16진수 문자열로 변환하여 myTag에 저장
  for (int i = 0; i < 4; i++) {
    myTag.concat(String(mfrc522.uid.uidByte[i], HEX));
    //myTag += (String(mfrc522.uid.uidByte[i], HEX));
  }

  myTag.toUpperCase();   // 영문 소문자를 대문자로 변환
  mfrc522.PICC_HaltA();  // 카드 읽기 중단
  return true;           // 등록 성공 (true 반환)
}

void loop() {
  // 새로운 태그가 감지되었는지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;  // 새로운 카드가 아니면 loop 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;  // 읽을 수 없으면 loop 시작으로 돌아감
  }

  String tagID = "";  // 새로 읽어 들일 UID를 저장하는 변수

  // 4바이트의 UID를 16진수 문자열로 조합
  for (int i = 0; i < 4; i++) {
    //tagID.concat(String(mfrc522.uid.uidByte[i], HEX));
    tagID += (String(mfrc522.uid.uidByte[i], HEX));
  }

  tagID.toUpperCase();   // 영문 소문자를 대문자로 변환
  mfrc522.PICC_HaltA();  // 카드 읽기 중단

  Serial.println("-------------------------------------!!");

  // 새로 인식된 태그의 UID가 등록된 마스터 태그와 일치하는지 비교
  if (tagID == myTag) {
    Serial.println("Access Granted !!!!");  // 일치할 경우
  } else {
    Serial.println("Access Denied !!!!");  // 불일치할 경우
  }
}