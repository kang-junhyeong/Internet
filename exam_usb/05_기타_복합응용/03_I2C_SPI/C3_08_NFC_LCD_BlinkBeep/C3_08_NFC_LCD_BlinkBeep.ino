/*
 * ==================================================================
 * 코드명   : C3_08_NFC_LCD_BlinkBeep
 * 분류     : [자체] RC522 + I2C LCD + LED 깜빡임으로 "삑" 소리 대신 알림 (부저 없는 비프)
 * 구현 기능: 태그를 대면 LCD 1행 "ACCESS GRANTED"/"ACCESS DENIED", 2행 UID 표시 + LED 비프 패턴:
 *              등록 카드  → 길게 1번  (삑———)      : ON 400ms
 *              미등록 카드 → 짧게 3번  (삑삑삑)     : ON 100ms / OFF 100ms × 3
 *              부팅 완료  → 짧게 2번
 *            깜빡임은 millis() 기반(비차단) 패턴 엔진이라 깜빡이는 동안에도 다음 태그를 읽을 수 있음.
 *            대기 화면 2행에 누적 "OK:3 NG:1" 표시.
 * 장/주차  : 11장 SPI + 10장 I2C + 4장 LED(millis 깜빡임) / 11주
 * 출처     : 자체 제작 (UID: original_code/CH11/CH11-02, LCD: CH10-04, millis 패턴: CH04 MillisBlink 원리)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1, (선택) LED 1 + 220Ω
 * 라이브러리: SPI, MFRC522, Wire, LiquidCrystal I2C
 * 핀 연결  : RC522 SDA(SS)-D8, SCK-D5, MOSI-D7, MISO-D6, RST-D0, 3.3V-3V, GND-GND
 *            LCD SDA-D2, SCL-D1, VCC-VU(5V), GND
 *            비프 LED: 온보드 LED D4(GPIO2, LOW=켜짐) — 배선 불필요
 *            (선택) 외부 LED: 3V ─ 220Ω ─ LED ─ D3(GPIO0), LOW=켜짐 (부팅 스트래핑 핀 → 부논리 배선)
 *            ★ RC522 + LCD 사용 시 남는 출력 핀은 D3, D4 뿐 (실제 부저를 쓴다면 D3 에 능동 부저 + 같은 패턴).
 * 시리얼   : 115200 bps
 * 입력 예시: (등록 카드를 댐) / (미등록 카드를 댐)
 * 예상 출력: UID : 97705AD3 → GRANTED (BEEP x1 long)    LCD "ACCESS GRANTED" / "UID:97705AD3"
 *            UID : A7F3D3   → DENIED  (BEEP x3 short)   LCD "ACCESS DENIED"  / "UID:A7F3D3"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 등록 UID 목록, LED 핀, 비프 시간/횟수
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
#define RST_PIN  16                  // D0
#define SS_PIN   15                  // D8
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소
const int BEEP_LED = D4;             // 비프 LED (온보드 LED)
const int BEEP_LED2 = D3;            // 두 번째(외부) LED, 사용 안 하면 -1
const int LED_ON  = LOW;             // 온보드 LED/부논리 배선 → LOW 가 켜짐
const int LED_OFF = HIGH;
const unsigned long LONG_ON = 400;   // 등록 카드: 길게 ON 시간
const unsigned long SHORT_ON = 100;  // 미등록 카드: 짧게 ON 시간
const unsigned long SHORT_OFF = 100; // 짧은 비프 사이 OFF 시간
const int DENY_BEEPS = 3;            // 미등록 카드 비프 횟수
const unsigned long HOLD_MS = 2500;  // 결과 화면 유지 시간
String registeredUID[] = {"97705AD3", "76F6E01F"}; // 등록 UID 목록
const bool ZERO_PAD = false;
// ===== [수정 구간 끝] =====

const int uidCount = sizeof(registeredUID) / sizeof(registeredUID[0]);
MFRC522 mfrc522(SS_PIN, RST_PIN);

// 비프 패턴 엔진 상태
int beepRemain = 0;             // 남은 비프 횟수
unsigned long beepOnMs = 0;     // 이번 패턴의 ON 시간
unsigned long beepOffMs = 0;    // 이번 패턴의 OFF 시간
boolean beepLedOn = false;      // 현재 LED 켜짐 여부
unsigned long beepLast = 0;     // 마지막 전환 시각

int okCount = 0, ngCount = 0;   // 누적 허가/거부 횟수
unsigned long resultTime = 0;
boolean showingResult = false;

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

// 대기 화면
void showIdle() {
  showLCD("Scan a card...", "OK:" + String(okCount) + " NG:" + String(ngCount));
}

// 비프 LED 출력
void beepWrite(boolean on) {
  beepLedOn = on;
  digitalWrite(BEEP_LED, on ? LED_ON : LED_OFF);
  if (BEEP_LED2 >= 0) digitalWrite(BEEP_LED2, on ? LED_ON : LED_OFF);
}

// 비프 시작: count 번, onMs 켜고 offMs 끄기
void startBeep(int count, unsigned long onMs, unsigned long offMs) {
  beepRemain = count;
  beepOnMs = onMs;
  beepOffMs = offMs;
  beepWrite(true);              // 첫 비프 즉시 ON
  beepLast = millis();
}

// 비프 패턴 진행 (loop 에서 계속 호출, 비차단)
void updateBeep() {
  if (beepRemain <= 0) return;
  unsigned long now = millis();
  if (beepLedOn && now - beepLast >= beepOnMs) {        // ON 시간 끝 → OFF
    beepWrite(false);
    beepLast = now;
    beepRemain--;                                       // 비프 1회 완료
  }
  else if (!beepLedOn && beepRemain > 0 && now - beepLast >= beepOffMs) { // OFF 끝 → 다음 ON
    beepWrite(true);
    beepLast = now;
  }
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

// 등록 여부
boolean isRegistered(String id) {
  for (int i = 0; i < uidCount; i++) if (registeredUID[i] == id) return true;
  return false;
}

// 1회 실행: 초기화 + 부팅 비프 2번
void setup() {
  Serial.begin(115200);
  pinMode(BEEP_LED, OUTPUT);
  if (BEEP_LED2 >= 0) pinMode(BEEP_LED2, OUTPUT);
  beepWrite(false);
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.init();
  lcd.backlight();
  showIdle();
  Serial.println();
  Serial.println("NFC + LCD + LED 비프 시작");
  startBeep(2, SHORT_ON, SHORT_OFF);   // 준비 완료 알림
}

// 반복: 비프 진행 → 결과 화면 복귀 → 태그 판별
void loop() {
  updateBeep();

  if (showingResult && millis() - resultTime >= HOLD_MS) {
    showIdle();
    showingResult = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String tagID = getTagID();
  mfrc522.PICC_HaltA();

  if (isRegistered(tagID)) {
    okCount++;
    Serial.println("UID : " + tagID + " → GRANTED (BEEP x1 long)");
    showLCD("ACCESS GRANTED", "UID:" + tagID);
    startBeep(1, LONG_ON, 0);
  }
  else {
    ngCount++;
    Serial.println("UID : " + tagID + " → DENIED (BEEP x" + String(DENY_BEEPS) + " short)");
    showLCD("ACCESS DENIED", "UID:" + tagID);
    startBeep(DENY_BEEPS, SHORT_ON, SHORT_OFF);
  }
  resultTime = millis();
  showingResult = true;
}
