/*
 * ==================================================================
 * 코드명   : CH11_02_MyUidReg
 * 분류     : [수업] 교재 실험 11-2 기반 (원문 오류 수정)
 * 구현 기능: 처음 댄 태그 UID 를 마스터로 등록 → 이후 등록 태그면 "Access Granted !!!!", 아니면 "Access Denied !!!!"
 * 장/주차  : 11장 SPI·RFID/NFC / 11주
 * 출처     : 교재 p.312~314 (실험 11-2, 스케치명 ESP8266_RC522_MyUidReg), original_code/CH11/CH11-02_MyUidReg_book.txt
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개 이상
 * 라이브러리: SPI(코어 내장), MFRC522 (GithubCommunity)
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (첫 태그 = 등록, 이후 태그를 뗐다 다시 대기)
 * 예상 출력: Tag Registration is necessary !!! / registered Tag : 97705AD3 / ---- !! / Access Granted !!!! (또는 Access Denied !!!!)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → RST_PIN, SS_PIN
 * 원본 대비: myTagRegister() 안의 값 없는 "return ;" → "return 0;" (bool 함수, 원본은 컴파일 오류/경고 원인).
 *            setup() 의 등록 대기 while 안에 delay(1) 추가(ESP8266 WDT 리셋 방지). 그 외 원문 그대로.
 *            ※ [주의] String(byte, HEX) 는 앞자리 0 을 채우지 않음: 0x0A → "A" (UID 길이가 달라짐).
 *              원본 비교 로직은 그대로 두었으며(같은 방식으로 만든 문자열끼리 비교하므로 동작은 함),
 *              UID 를 화면에 표시하거나 미리 적어 둔 UID 와 비교할 때는 _EXTRA_자체제작/CH11_X01 의 0 채움 방식 사용.
 *            ※ 대시(-) 개수는 교재 스캔에서 근사.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN   15  // MFRC522 SS에 연결된 핀 번호 변수 정의  (D8, GPIO15)
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
String myTag = "";            // 등록할 UID를 저장하는 변수
boolean successReg = false;   // 등록 성공 여부를 저장하는 변수

// 초기화 후 첫 태그가 등록될 때까지 대기
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();           // SPI 인터페이스 초기화
  mfrc522.PCD_Init();    // MFRC522 RFID 리더기 초기화

  Serial.println();
  Serial.println("Tag Registration is necessary !!!"); //문자열 출력

  while (!successReg) { // 등록 성공 여부 확인
    successReg = myTagRegister(); // UID 등록 함수 호출
    delay(1); // [추가] 대기 루프 중 ESP8266 WDT 리셋 방지(yield)
  }
  successReg = false; // 등록 성공 여부 초기화
  Serial.println("registered Tag : " + myTag); //문자열 출력
}

// 태그를 읽어 myTag 에 UID(HEX 대문자) 저장. 성공 1, 실패 0
boolean myTagRegister(void) {
  if ( ! mfrc522.PICC_IsNewCardPresent()) { // 새로운 태그가 감지되었는지 확인
    return 0; // 새로운 카드가 아니면 0 반환 (setup 의 while 이 다시 호출)
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  // 1을 리턴하면 (읽으면) RFID 카드의 UID와 SAK을 읽어 mfrc522.uid 구조체에 저장
  if ( ! mfrc522.PICC_ReadCardSerial()) { // PICC의 UID와 SAK을 읽을 수 있는지 확인
    return 0; // [수정] 원본 "return ;" → 값 없는 return 은 bool 함수에서 오류
  }

  for (int i = 0; i < 4 ; i++) { // 4바이트의 UID를 등록
    myTag.concat(String(mfrc522.uid.uidByte[i], HEX)); //16진수로 변환하여 문자열에 추가 (0 채움 없음!)
  }
  myTag.toUpperCase(); // 대문자로 변환
  mfrc522.PICC_HaltA(); // 읽기 중단
  return 1;
}

// 새 태그 UID 를 등록 UID 와 비교
void loop() {
  if ( ! mfrc522.PICC_IsNewCardPresent()) { // 새로운 태그가 감지되었는지 확인
    return ;
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  if ( ! mfrc522.PICC_ReadCardSerial()) { // PICC의 UID와 SAK을 읽을 수 있는지 확인
    return ; // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  String tagID = ""; // 새로 읽어 들일 UID를 저장하는 변수
  for (int i = 0; i < 4 ; i++) { // 4바이트의 UID
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX)); //16진수로 변환하여 문자열에 추가
  }
  tagID.toUpperCase(); // 대문자로 변환
  mfrc522.PICC_HaltA(); // 읽기를 중단

  Serial.println("------------------------------------------------ !!");
  if (tagID == myTag) { // 새로 읽어 들인 UID가 등록된 것인지 확인
    Serial.println("Access Granted !!!!"); //문자열 출력
  }
  else {
    Serial.println("Access Denied !!!!"); //문자열 출력
  }
}
