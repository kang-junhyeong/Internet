/*
 * ==================================================================
 * 코드명   : C3_05_NFC_UID_LCD
 * 분류     : [자체] 11장 RC522(SPI) + 10장 I2C LCD 결합 (UID 를 LCD 에 표시)
 * 구현 기능: 태그를 대면 LCD 1행 "UID:97705AD3", 2행 "MIFARE 1KB  #3"(카드 종류 + 누적 태깅 횟수) 표시,
 *            시리얼에 UID·종류·바이트 수 출력. 같은 카드를 계속 대고 있으면 중복으로 세지 않음(HaltA).
 *            IDLE_MS 동안 태그가 없으면 LCD 를 "Scan a tag..." 대기 화면으로 복귀.
 * 장/주차  : 11장 SPI + 10장 I2C / 11주
 * 출처     : 자체 제작 (UID: original_code/CH11/CH11-02 방식, 카드 종류: CH11-01 PICC_GetType/GetTypeName,
 *            LCD: CH10-04 방식)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1, MIFARE 카드/태그
 * 라이브러리: SPI, MFRC522, Wire, LiquidCrystal I2C
 * 핀 연결  : RC522 SDA(SS)-D8, SCK-D5, MOSI-D7, MISO-D6, RST-D0, 3.3V-3V, GND-GND
 *            LCD SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-VU(5V), GND-GND
 *            ★ RC522(D0,D5~D8) 와 LCD(D1,D2) 는 충돌 없음. 남는 핀 D3, D4, A0.
 *              3V 핀 전류 부족으로 LCD 가 흐리면 LCD VCC 를 VU(5V) 에 연결.
 * 시리얼   : 115200 bps
 * 입력 예시: (태그를 댐)
 * 예상 출력: LCD "UID:97705AD3    " / "MIFARE 1KB   #1 "
 *            시리얼 "UID : 97705AD3 (4 bytes, MIFARE 1KB) count=1"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 대기 복귀 시간, ZERO_PAD
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>               // SPI 라이브러리
#include <MFRC522.h>           // RC522 라이브러리
#include <Wire.h>              // I2C 라이브러리
#include <LiquidCrystal_I2C.h> // LCD 라이브러리

// ===== [시험 수정 구간] =====
#define RST_PIN  16                   // D0
#define SS_PIN   15                   // D8
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const unsigned long IDLE_MS = 5000;   // 이 시간 동안 태그 없으면 대기 화면
const bool ZERO_PAD = false;          // true: "0A" 처럼 0 채움 / false: 교재 방식
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
int tagCount = 0;               // 누적 태깅 횟수
unsigned long lastTagTime = 0;  // 마지막 태깅 시각
boolean showingTag = false;     // 태그 정보 표시 중

// 16칸 공백 채움
String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 두 줄 출력
void showLCD(String line1, String line2) {
  lcd.setCursor(0, 0); lcd.print(pad16(line1));
  lcd.setCursor(0, 1); lcd.print(pad16(line2));
}

// UID → 대문자 HEX 문자열
String getTagID() {
  String tagID = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (ZERO_PAD && mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  tagID.toUpperCase();
  return tagID;
}

// 1회 실행: 초기화
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.init();
  lcd.backlight();
  showLCD("RFID + I2C LCD", "Scan a tag...");
  Serial.println();
  Serial.println("태그를 대면 UID 를 LCD 에 표시합니다.");
}

// 반복: 태그 읽기 → LCD 표시 / 대기 화면 복귀
void loop() {
  if (showingTag && millis() - lastTagTime >= IDLE_MS) {
    showLCD("RFID + I2C LCD", "Scan a tag...");
    showingTag = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String tagID = getTagID();
  MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak); // 카드 종류
  String typeName = String(mfrc522.PICC_GetTypeName(piccType));         // 예: "MIFARE 1KB"
  int uidBytes = mfrc522.uid.size;
  mfrc522.PICC_HaltA();
  tagCount++;

  // 2행: 종류(최대 11자) + "#횟수" 오른쪽 정렬
  String cnt = "#" + String(tagCount);
  String shortType = typeName;
  if (shortType.length() > 11) shortType = shortType.substring(0, 11);
  String line2 = shortType;
  while (line2.length() + cnt.length() < 16) line2 += " ";
  line2 += cnt;

  // 4바이트 UID = 최대 8자 → "UID:"+8 = 12자 / 7바이트 UID(14자)는 "UID:" 없이 표시
  if (tagID.length() <= 12) showLCD("UID:" + tagID, line2);
  else                      showLCD(tagID, line2);
  Serial.println("UID : " + tagID + " (" + String(uidBytes) + " bytes, " + typeName + ") count=" + String(tagCount));

  lastTagTime = millis();
  showingTag = true;
}
