/*
 * ==================================================================
 * 코드명   : CH11_X02_RegisteredCard_RGB
 * 분류     : [자체] 실험 11-2 + 4장 RGB LED 결합 (등록/미등록 카드 판별)
 * 구현 기능: 미리 등록한 UID 목록과 비교 → 등록 카드면 초록 LED + "Access Granted", 미등록이면 빨강 LED + "Access Denied".
 *            LED 는 HOLD_MS(2초) 후 꺼짐. 시리얼 "reg" 입력 후 태그를 대면 그 UID 를 목록에 추가(전원 끄면 사라짐).
 * 장/주차  : 11장 SPI·RFID/NFC (+4장 디지털출력) / 11주
 * 출처     : 자체 제작 (기반: original_code/CH11/CH11-02_MyUidReg_book.txt, UID 0 채움은 CH11_X01)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개 이상, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 *            RGB LED R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통(-)-GND   ※ RC522 와 핀 충돌 없음
 *            (애노드 공통 RGB 이면 공통을 3V 에, LED_ON LOW / LED_OFF HIGH 로 변경)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (태그를 댐)   /   reg  (다음에 댄 태그를 등록)   /   list  (등록 목록 출력)
 * 예상 출력: UID : 97705AD3 → Access Granted !!!! (초록)   /   UID : 0A7F03D3 → Access Denied !!!! (빨강)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → registeredUID[] 목록(먼저 CH11_X01 로 UID 확인), 핀, 유지 시간
 * 원본 대비: (자체)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // D0
#define SS_PIN   15  // D8
#define RED_PIN   D1 // RGB 빨강
#define GREEN_PIN D2 // RGB 초록
#define BLUE_PIN  D3 // RGB 파랑 (대기 표시용)
#define LED_ON  HIGH // 캐소드 공통 → HIGH 가 켜짐
#define LED_OFF LOW
const unsigned long HOLD_MS = 2000; // 결과 LED 유지 시간
const int MAX_UID = 10;             // 최대 등록 수
String registeredUID[MAX_UID] = {"97705AD3", "76F6E01F"}; // 등록 UID (0 채움 대문자 HEX, 공백 없이)
int uidCount = 2;                   // 위 목록에 실제로 넣은 개수
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
unsigned long ledOnTime = 0;      // LED 를 켠 시각
boolean ledActive = false;        // 결과 LED 가 켜져 있는지
boolean regMode = false;          // 다음 태그를 등록할지

// UID 를 0 채움 대문자 HEX 문자열로 변환
String getUidString() {
  String s = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) s += "0";
    s += String(mfrc522.uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// RGB LED 색 설정 (각 1=켜짐, 0=꺼짐)
void RGBLED_Display(int r, int g, int b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// 등록 목록에 있는지 확인
boolean isRegistered(String uid) {
  for (int i = 0; i < uidCount; i++) {
    if (registeredUID[i] == uid) return true;
  }
  return false;
}

// 초기화
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  Serial.println();
  Serial.println("태그를 대세요 (명령: reg = 다음 태그 등록, list = 목록)");
}

// 시리얼 명령, 태그 판별, LED 자동 끄기
void loop() {
  // 시리얼 명령 처리
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reg")) {
      regMode = true;
      RGBLED_Display(0, 0, 1); // 파랑 = 등록 대기
      Serial.println("등록 모드: 등록할 태그를 대세요");
    } else if (cmd.equalsIgnoreCase("list")) {
      Serial.println("등록 UID 목록:");
      for (int i = 0; i < uidCount; i++) Serial.println("  " + String(i + 1) + ") " + registeredUID[i]);
    }
  }

  // 결과 LED 유지 시간이 지나면 끄기
  if (ledActive && millis() - ledOnTime >= HOLD_MS) {
    RGBLED_Display(0, 0, 0);
    ledActive = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return; // 새 태그 확인
  if (!mfrc522.PICC_ReadCardSerial()) return;   // UID 읽기

  String tagID = getUidString();
  mfrc522.PICC_HaltA(); // 읽기 중단
  Serial.println("------------------------------");
  Serial.println("UID : " + tagID);

  if (regMode) { // 등록 모드
    regMode = false;
    if (isRegistered(tagID)) Serial.println("이미 등록된 태그");
    else if (uidCount >= MAX_UID) Serial.println("등록 공간 없음");
    else {
      registeredUID[uidCount++] = tagID;
      Serial.println("등록 완료 : " + tagID);
    }
    RGBLED_Display(0, 0, 0);
    return;
  }

  if (isRegistered(tagID)) {
    Serial.println("Access Granted !!!!");
    RGBLED_Display(0, 1, 0); // 초록
  } else {
    Serial.println("Access Denied !!!!");
    RGBLED_Display(1, 0, 0); // 빨강
  }
  ledOnTime = millis();
  ledActive = true;
}
