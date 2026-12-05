/*
 * ==================================================================
 * 코드명   : CH11_X03_CardAction_LED
 * 분류     : [자체] 카드별 동작 (카드 A → LED ON, 카드 B → LED OFF)
 * 구현 기능: 카드 A UID 를 대면 LED 켜기, 카드 B UID 를 대면 LED 끄기, 그 외 카드는 "Unknown card" 출력.
 *            UID 를 미리 모르면 LEARN_MODE=true 로 두고 처음 댄 카드 = A, 두 번째 = B 로 자동 등록.
 * 장/주차  : 11장 SPI·RFID/NFC (+4장 디지털출력) / 11주
 * 출처     : 자체 제작 (기반: original_code/CH11/CH11-02_MyUidReg_book.txt)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 태그 2개, LED 1 + 220Ω
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 *            LED (+)-220Ω-D1(GPIO5), (-)-GND
 *            ※ 표준 외부 LED 핀 D5 는 RC522 SCK 와 충돌 → D1 사용 (D1 이 LCD 와 겹치면 D2/D3 또는 온보드 D4)
 *            ※ 온보드 LED(D4) 도 같이 켜고 끔(부논리) — 배선 없이 확인 가능
 * 시리얼   : 115200 bps
 * 입력 예시: (카드 A 를 댐) → LED ON, (카드 B 를 댐) → LED OFF
 * 예상 출력: UID : 97705AD3 → Card A → LED ON   /   UID : 76F6E01F → Card B → LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → CARD_A, CARD_B (CH11_X01 로 UID 확인), LED_PIN, LEARN_MODE
 * 원본 대비: (자체)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>     // SPI 라이브러리 삽입
#include <MFRC522.h> // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16      // D0
#define SS_PIN   15      // D8
#define LED_PIN  D1      // 외부 LED (D5 는 SCK 라 사용 불가)
#define BOARD_LED D4     // 온보드 LED (LOW=ON)
String CARD_A = "97705AD3";      // LED ON 카드 (0 채움 대문자 HEX)
String CARD_B = "76F6E01F";      // LED OFF 카드
const boolean LEARN_MODE = false; // true: 처음 댄 카드=A, 두 번째=B 로 자동 등록
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
int learnStep = 0;                // LEARN_MODE 진행 단계 (0: A 대기, 1: B 대기, 2: 완료)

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

// LED 켜기/끄기 (외부 LED + 온보드 LED)
void setLED(boolean on) {
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  digitalWrite(BOARD_LED, on ? LOW : HIGH); // 온보드는 부논리
}

// 초기화
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOARD_LED, OUTPUT);
  setLED(false);
  Serial.println();
  if (LEARN_MODE) Serial.println("학습 모드: 카드 A(켜기용)를 대세요");
  else Serial.println("카드 A=" + CARD_A + " (ON), 카드 B=" + CARD_B + " (OFF)");
}

// 태그를 읽어 카드별 동작 수행
void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String tagID = getUidString();
  mfrc522.PICC_HaltA();
  Serial.print("UID : " + tagID + " → ");

  if (LEARN_MODE && learnStep < 2) { // 학습 모드 등록
    if (learnStep == 0) {
      CARD_A = tagID; learnStep = 1;
      Serial.println("Card A 등록. 이제 카드 B(끄기용)를 대세요");
    } else if (tagID != CARD_A) {
      CARD_B = tagID; learnStep = 2;
      Serial.println("Card B 등록. 사용 시작");
    } else {
      Serial.println("A 와 다른 카드를 대세요");
    }
    return;
  }

  // ===== [시험 수정 구간: 명령 처리] =====
  if (tagID == CARD_A) {
    setLED(true);
    Serial.println("Card A → LED ON");
  } else if (tagID == CARD_B) {
    setLED(false);
    Serial.println("Card B → LED OFF");
  } else {
    Serial.println("Unknown card");
  }
  // ===== [명령 처리 끝] =====
}
