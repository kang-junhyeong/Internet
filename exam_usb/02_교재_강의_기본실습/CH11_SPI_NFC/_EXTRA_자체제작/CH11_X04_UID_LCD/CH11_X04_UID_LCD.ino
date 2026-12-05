/*
 * ==================================================================
 * 코드명   : CH11_X04_UID_LCD
 * 분류     : [자체] 11장 RC522(SPI) + 10장 I2C LCD 결합
 * 구현 기능: 태그를 대면 LCD 1행 "UID:97705AD3", 2행 "Tag count: 3" (+ 등록 카드면 "OK", 아니면 "NO") 표시.
 *            3초 동안 태그가 없으면 LCD 를 "Scan a tag..." 로 되돌림.
 * 장/주차  : 11장 SPI·RFID/NFC + 10장 I2C / 11주
 * 출처     : 자체 제작 (RC522 부분: original_code/CH11/CH11-02, LCD 부분: CH10-03 방식 init/backlight)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1, MIFARE 태그
 * 라이브러리: SPI(코어 내장), MFRC522, Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 *            LCD SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V(또는 VU 5V), GND-GND
 *            ★ 핀 충돌 검토: RC522 = D0, D5, D6, D7, D8 / LCD = D1, D2 → 겹치는 핀 없음, 함께 사용 가능.
 *              남는 핀: D3(GPIO0), D4(GPIO2, 온보드 LED), A0 — 둘 다 부팅 스트래핑 핀이므로 출력용으로만 권장.
 *              3V 핀 전류: RC522(~26mA) + LCD 백라이트(수십 mA) → LCD 글자가 흐리면 LCD VCC 를 VU(5V)에 연결.
 * 시리얼   : 115200 bps
 * 입력 예시: (태그를 댐)
 * 예상 출력: LCD "UID:97705AD3" / "Tag count: 1  OK"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, MY_TAG(등록 UID, "" 면 OK/NO 표시 안 함), 복귀 시간
 * 원본 대비: (자체) UID 는 0 채움 HEX(CH11_X01 방식).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>               // SPI 라이브러리 삽입
#include <MFRC522.h>           // RFID 리더 MFRC522 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16                 // D0
#define SS_PIN   15                 // D8
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD 주소 (안 되면 0x3F)
String MY_TAG = "97705AD3";         // 등록 UID ("" 이면 OK/NO 표시 안 함)
const unsigned long IDLE_MS = 3000; // 이 시간 후 대기 화면으로
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
int tagCount = 0;                 // 태깅 횟수
unsigned long lastTagTime = 0;    // 마지막 태깅 시각
boolean showingTag = false;       // 태그 정보를 표시 중인지

// 문자열을 16칸이 될 때까지 공백으로 채움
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

// 초기화 (LCD 는 Wire 를, RC522 는 SPI 를 사용 — 서로 독립)
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.init();      // 내부에서 Wire.begin() 호출 (SDA=D2, SCL=D1)
  lcd.backlight();
  showLCD("RFID + I2C LCD", "Scan a tag...");
}

// 태그를 읽어 LCD 에 UID 표시, 일정 시간 후 대기 화면
void loop() {
  if (showingTag && millis() - lastTagTime >= IDLE_MS) {
    showLCD("RFID + I2C LCD", "Scan a tag...");
    showingTag = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String tagID = getUidString();
  mfrc522.PICC_HaltA();
  tagCount++;

  String line2 = "Tag count: " + String(tagCount);
  if (MY_TAG.length() > 0) {
    while (line2.length() < 14) line2 += " ";
    line2 += (tagID == MY_TAG) ? "OK" : "NO";
  }
  showLCD("UID:" + tagID, line2);   // 4바이트 UID 는 "UID:"+8자 = 12자 → 한 줄에 들어감
  Serial.println("UID : " + tagID + "  (" + line2 + ")");

  lastTagTime = millis();
  showingTag = true;
}
