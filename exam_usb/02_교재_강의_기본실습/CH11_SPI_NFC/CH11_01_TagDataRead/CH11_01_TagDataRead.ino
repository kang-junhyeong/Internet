/*
 * ==================================================================
 * 코드명   : CH11_01_TagDataRead
 * 분류     : [수업] 교재 실험 11-1 기반 (강의 슬라이드 14 캡처 코드와 동일 구조)
 * 구현 기능: 태그를 대면 UID, SAK, PICC 타입, 1K 데이터 블록 전체(섹터 15→0)를 시리얼 모니터에 출력
 * 장/주차  : 11장 SPI·RFID/NFC / 11주(강의 [11주] SPI 통신_NFC.pptx)
 * 출처     : 교재 p.308~311 (실험 11-1, 스케치명 ESP8266_RC522_rfidTagDataRead), 강의 슬라이드 13~14
 *            original_code/CH11/CH11-01_rfidTagDataRead_book.txt, CH11-01_TagRead_lec.txt
 * 준비 부품: NodeMCU 1, RFID-RC522(MFRC522) 1, MIFARE Classic 1K 카드/키태그
 * 라이브러리: SPI(코어 내장), MFRC522 (GithubCommunity 1.4.11)
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12),
 *            IRQ-연결안함, GND-GND, RST-D0(GPIO16), 3.3V-3V (5V 금지)
 * 시리얼   : 115200 bps
 * 입력 예시: (태그를 리더에 1~2cm 로 대고 덤프가 끝날 때까지 유지)
 * 예상 출력: Card UID: 97 70 5A D3 / Card SAK: 08 / PICC type: MIFARE 1KB / Sector Block 0 1 2 ... 블록 덤프
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RST_PIN, SS_PIN
 * 원본 대비: 교재판 그대로(수정 없음). ※ 강의 캡처는 RST_PIN 2(D4) — 배선(D0)과 코드가 같아야 함 → 16 사용.
 *            ※ 태그를 너무 빨리 떼면 "MIFARE_Read() failed: The CRC_A does not match" / Timeout 출력(정상 현상).
 *            ※ 교재 "SAK=0x80이면 Mifare 1KB" 는 오기 — 실제 출력은 08.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)  ※ 강의 캡처는 2(D4)
#define SS_PIN   15  // MFRC522 SS에 연결된 핀 번호 변수 정의  (D8, GPIO15)
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 인스턴스 생성

// 시리얼, SPI, 리더 초기화
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();           // SPI 인터페이스 초기화
  mfrc522.PCD_Init();    // MFRC522 RFID 리더기 초기화
  mfrc522.PCD_DumpVersionToSerial(); // MFRC522 RFID 리더기 펌웨어 버전을 출력
  Serial.println(F("Scan PICC to see UID, SAK, type, and data blocks..."));
}

// 새 태그가 있으면 태그 정보 전체 출력
void loop() {
  if ( ! mfrc522.PICC_IsNewCardPresent()) { // 새로운 태그가 감지되었는지 확인
    return ; // 새로운 카드가 아니면 loop 함수의 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  // 1을 리턴하면 (읽으면) RFID 카드의 UID와 SAK을 읽어 mfrc522.uid 구조체에 저장
  if ( ! mfrc522.PICC_ReadCardSerial()) { // PICC의 UID와 SAK을 읽을 수 있는지 확인
    return ; // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력, PICC를 너무 일찍
  // 제거하면 읽는 것을 중단하는 PICC_HaltA() 함수가 실행되고 Timeout 메시지 출력
  mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
}
