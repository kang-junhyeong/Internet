/*
 * ==================================================================
 * 코드명   : C3_04_NFC_LED_GreenRed
 * 분류     : [자체] 11장 RC522(SPI) + 4장 LED 결합 (등록 카드 → 초록 / 미등록 → 빨강)
 * 구현 기능: 태그를 대면 UID 를 읽어 등록 목록(registeredUID[])과 비교 →
 *            등록 카드: 초록 LED HOLD_MS 동안 ON + "Access Granted !!!!"
 *            미등록 카드: 빨강 LED HOLD_MS 동안 ON + "Access Denied !!!!"
 *            대기 중에는 파랑 LED ON (태그를 기다리는 중 표시, BLUE_PIN 을 -1 로 하면 사용 안 함)
 * 장/주차  : 11장 SPI·RFID/NFC + 4장 디지털출력 / 11주
 * 출처     : 자체 제작 (UID 문자열 만들기: original_code/CH11/CH11-02_MyUidReg_book.txt 의
 *            String(uidByte[i], HEX) + toUpperCase() 방식 그대로)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 카드/태그 2개 이상, RGB LED(캐소드 공통) 1 + 220Ω 3
 *            (또는 초록 LED 1 + 빨강 LED 1)
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통(-)-GND  (교재 표준 RGB 핀 그대로 — LCD 없음)
 *            ★ 핀 예산: RC522 가 D0,D5,D6,D7,D8 사용 → 남는 핀 D1,D2,D3,D4,A0 (A0 는 입력 전용).
 *              LCD(I2C D1/D2)까지 함께 쓰면 LED 는 D3/D4 만 남음 → C3_06/C3_07/C3_08 참고
 *              (D3/D4 는 부팅 스트래핑 핀: LED 를 "3V-저항-LED-핀" 으로 연결하고 LOW=켜짐으로 쓰는 것이 안전).
 * 시리얼   : 115200 bps
 * 입력 예시: (태그를 댐)  /  시리얼 LIST (등록 목록 출력)
 * 예상 출력: UID : 97705AD3
 *            Access Granted !!!!   (초록 2초)
 *            UID : A7F3D3          → Access Denied !!!!  (빨강 2초)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → registeredUID[] (먼저 태그를 대서 시리얼에 찍힌 UID 를 복사), 핀, 유지 시간
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16      // D0(GPIO16) MFRC522 RST
#define SS_PIN   15      // D8(GPIO15) MFRC522 SS(SDA)
const int GREEN_PIN = D2;  // 등록 카드 표시 (RGB 의 G)
const int RED_PIN   = D1;  // 미등록 카드 표시 (RGB 의 R)
const int BLUE_PIN  = D3;  // 대기 표시 (사용 안 하면 -1)
const int LED_ON  = HIGH;  // 캐소드 공통/일반 LED(핀→LED→GND) = HIGH 가 켜짐 (반대 배선이면 LOW)
const int LED_OFF = LOW;
const unsigned long HOLD_MS = 2000; // 결과 LED 유지 시간
const bool ZERO_PAD = false;        // true: 0x0A → "0A" (0 채움) / false: 교재처럼 "A"
String registeredUID[] = {"97705AD3", "76F6E01F"}; // 등록 UID 목록 (대문자, 공백 없이)
// ===== [수정 구간 끝] =====

const int uidCount = sizeof(registeredUID) / sizeof(registeredUID[0]); // 등록 개수 자동 계산
MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
unsigned long resultTime = 0;     // 결과 LED 를 켠 시각
boolean showingResult = false;    // 결과 표시 중인지

// 태그 UID 를 대문자 HEX 문자열로 (교재 방식)
String getTagID() {
  String tagID = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (ZERO_PAD && mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX)); // 16진수로 변환하여 추가
  }
  tagID.toUpperCase(); // 대문자로 변환
  return tagID;
}

// 등록된 UID 인지 확인
boolean isRegistered(String id) {
  for (int i = 0; i < uidCount; i++) {
    if (registeredUID[i] == id) return true;
  }
  return false;
}

// LED 상태 지정 (r,g,b: true=켜기)
void setLED(boolean r, boolean g, boolean b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  if (BLUE_PIN >= 0) digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// 1회 실행: SPI, RC522, LED 초기화
void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  if (BLUE_PIN >= 0) pinMode(BLUE_PIN, OUTPUT);
  setLED(false, false, true);   // 대기: 파랑

  SPI.begin();          // SPI 인터페이스 초기화
  mfrc522.PCD_Init();   // MFRC522 초기화
  Serial.println();
  Serial.println("NFC 출입 판별 시작 — 태그를 대세요 (LIST: 등록 목록)");
}

// 반복: 결과 LED 시간 처리 + 태그 판별
void loop() {
  // 시리얼 LIST 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim(); cmd.toUpperCase();
    if (cmd == "LIST") {
      for (int i = 0; i < uidCount; i++) Serial.println(String(i + 1) + ") " + registeredUID[i]);
    }
  }

  // 결과 표시 시간이 지나면 대기 상태로
  if (showingResult && millis() - resultTime >= HOLD_MS) {
    setLED(false, false, true);
    showingResult = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return; // 새 태그 없음
  if (!mfrc522.PICC_ReadCardSerial()) return;   // UID 읽기 실패

  String tagID = getTagID();
  mfrc522.PICC_HaltA(); // 읽기 중단

  Serial.println("------------------------------------------------");
  Serial.println("UID : " + tagID);
  if (isRegistered(tagID)) {
    Serial.println("Access Granted !!!!");
    setLED(false, true, false);   // 초록
  }
  else {
    Serial.println("Access Denied !!!!");
    setLED(true, false, false);   // 빨강
  }
  resultTime = millis();
  showingResult = true;
}
