/*
 * ==================================================================
 * 코드명   : CH11_X01_UidHexString
 * 분류     : [자체] 실험 11-2 UID 문자열 만들기 보완 (앞자리 0 채움)
 * 구현 기능: 태그 UID 를 2자리씩 0 을 채운 대문자 HEX String 으로 변환해 출력 (예: 0A 7F 03 D3 → "0A7F03D3").
 *            uid.size(4/7/10바이트) 만큼 처리. 원본 방식("A7F3D3")과 나란히 출력해 차이를 보여 줌.
 *            ★ 다른 스케치(등록 카드 비교, LCD 표시, LoRa 전송)에 getUidString() 함수만 복사해서 사용.
 * 장/주차  : 11장 SPI·RFID/NFC / 11주
 * 출처     : 자체 제작 (기반: original_code/CH11/CH11-02_MyUidReg_book.txt 의 concat(String(b, HEX)))
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 태그
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (태그를 댐)
 * 예상 출력: UID(0 채움) : 0A7F03D3  /  UID(띄어쓰기) : 0A 7F 03 D3  /  원본 방식 : A7F3D3  /  type : MIFARE 1KB
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RST_PIN, SS_PIN
 * 원본 대비: (자체) if (b < 0x10) s += "0"; 로 앞자리 0 보완, 4바이트 고정 대신 uid.size 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // D0
#define SS_PIN   15  // D8
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성

// UID 를 0 채움 대문자 HEX 문자열로 변환 (sep: 바이트 사이 구분자, "" 이면 붙여 씀)
String getUidString(String sep) {
  String s = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (i > 0) s += sep;
    if (mfrc522.uid.uidByte[i] < 0x10) s += "0"; // 앞자리 0 채움
    s += String(mfrc522.uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// 원본(교재 11-2) 방식: 0 채움 없음 — 비교용
String getUidStringOriginal() {
  String s = "";
  for (int i = 0; i < 4; i++) s.concat(String(mfrc522.uid.uidByte[i], HEX));
  s.toUpperCase();
  return s;
}

// 초기화
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println();
  Serial.println("태그를 대면 UID 를 출력합니다");
}

// 태그를 읽어 UID 문자열 출력
void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return; // 새 태그 확인
  if (!mfrc522.PICC_ReadCardSerial()) return;   // UID 읽기

  Serial.println("------------------------------");
  Serial.println("UID(0 채움)   : " + getUidString(""));
  Serial.println("UID(띄어쓰기) : " + getUidString(" "));
  Serial.println("원본 방식     : " + getUidStringOriginal());
  Serial.print("UID 길이      : "); Serial.println(mfrc522.uid.size);
  MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
  Serial.print("type          : "); Serial.println(mfrc522.PICC_GetTypeName(piccType));

  mfrc522.PICC_HaltA(); // 읽기 중단 (같은 태그는 뗐다 다시 대야 다시 읽힘)
}
