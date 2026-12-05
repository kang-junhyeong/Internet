/*
 * ==================================================================
 * 코드명   : C3_06_NFC_RegMode_LCD_LED
 * 분류     : [자체] RC522 + I2C LCD + LED 2개 + 시리얼 명령 (등록 모드가 있는 출입 관리)
 * 구현 기능: 평소(판별 모드): 태그 → 등록 카드면 초록 LED + LCD "ACCESS GRANTED", 미등록이면 빨강 LED + "ACCESS DENIED"
 *            시리얼 명령:
 *              REG    → 등록 모드: 다음에 대는 카드를 목록에 추가 (REG_TIMEOUT 지나면 자동 취소)
 *              DEL    → 삭제 모드: 다음에 대는 카드를 목록에서 삭제
 *              LIST   → 등록 목록 출력        CLEAR → 전체 삭제        CANCEL → 모드 취소
 *            등록 목록은 RAM 에 저장(전원 끄면 초기 목록으로 돌아감).
 * 장/주차  : 11장 SPI(실험 11-2 MyUidReg 확장) + 10장 I2C + 4장 LED / 11주
 * 출처     : 자체 제작 (기반: original_code/CH11/CH11-02_MyUidReg_book.txt — 등록 후 비교 구조, UID 문자열 방식)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1, 초록 LED 1, 빨강 LED 1, 220Ω~1KΩ 2, MIFARE 카드 2개 이상
 * 라이브러리: SPI, MFRC522, Wire, LiquidCrystal I2C
 * 핀 연결  : RC522 SDA(SS)-D8, SCK-D5, MOSI-D7, MISO-D6, RST-D0, 3.3V-3V, GND-GND
 *            LCD SDA-D2, SCL-D1, VCC-VU(5V), GND
 *            초록 LED: 3V ─ 220Ω ─ LED(+ → -) ─ D3(GPIO0)     ← 핀이 LOW 일 때 켜짐
 *            빨강 LED: 3V ─ 220Ω ─ LED(+ → -) ─ D4(GPIO2)     ← 핀이 LOW 일 때 켜짐 (온보드 LED 도 같이 켜짐)
 *            ★ 핀 예산: RC522(D0,D5,D6,D7,D8) + LCD(D1,D2) → 남는 출력 핀은 D3, D4 뿐.
 *              D3/D4 는 부팅 스트래핑 핀(부팅 순간 HIGH 여야 함) → LED 를 핀→GND 로 달면 부팅 실패 가능,
 *              그래서 "3V→저항→LED→핀"(부논리, LOW=켜짐) 배선을 사용. 외부 LED 가 없으면 D4 온보드 LED 만으로도 확인 가능.
 *              (핀이 더 필요하면: RC522 RST 를 3V 에 직결하고 RST_PIN 을 MFRC522::UNUSED_PIN 으로 → D0 확보)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: REG → (카드 A 를 댐) → (카드 A 를 다시 댐) → LIST → DEL → (카드 A) → CLEAR
 * 예상 출력: [REG] 등록할 카드를 대세요 (10초)
 *            [REG] 등록 완료: 97705AD3 (총 1개)      LCD "REGISTERED" / "97705AD3"
 *            UID : 97705AD3 → ACCESS GRANTED         LCD "ACCESS GRANTED" / "UID:97705AD3"  (초록 2초)
 *            UID : A7F3D3   → ACCESS DENIED          (빨강 2초)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 초기 등록 목록, LED 핀/논리, 유지 시간, 등록 대기 시간
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
#define RST_PIN  16                  // D0 (RST 를 3V 직결 시 MFRC522::UNUSED_PIN)
#define SS_PIN   15                  // D8
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소
const int GREEN_PIN = D3;            // 등록 카드 LED
const int RED_PIN   = D4;            // 미등록 카드 LED (온보드 LED 와 같은 핀)
const int LED_ON  = LOW;             // 3V-저항-LED-핀 배선 → LOW 가 켜짐
const int LED_OFF = HIGH;
const unsigned long HOLD_MS = 2000;        // 결과 표시 유지 시간
const unsigned long REG_TIMEOUT = 10000;   // 등록/삭제 모드 대기 시간
const int MAX_UID = 10;                    // 최대 등록 수
String registeredUID[MAX_UID] = {"97705AD3"}; // 초기 등록 목록
int uidCount = 1;                          // 초기 목록 개수 (위 개수와 맞출 것, 비우려면 0)
const bool ZERO_PAD = false;               // UID 0 채움 여부
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);

const int MODE_CHECK = 0;   // 판별 모드
const int MODE_REG = 1;     // 등록 모드
const int MODE_DEL = 2;     // 삭제 모드
int mode = MODE_CHECK;
unsigned long modeStart = 0;    // 등록/삭제 모드 시작 시각
unsigned long resultTime = 0;   // 결과 표시 시작 시각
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

// LED 지정
void setLED(boolean green, boolean red) {
  digitalWrite(GREEN_PIN, green ? LED_ON : LED_OFF);
  digitalWrite(RED_PIN, red ? LED_ON : LED_OFF);
}

// 대기 화면
void showIdle() {
  setLED(false, false);
  showLCD("NFC ACCESS", "Reg:" + String(uidCount) + " Scan card");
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

// 목록에서 위치 찾기 (없으면 -1)
int findUID(String id) {
  for (int i = 0; i < uidCount; i++) {
    if (registeredUID[i] == id) return i;
  }
  return -1;
}

// 등록
void addUID(String id) {
  if (findUID(id) >= 0) {
    Serial.println("[REG] 이미 등록된 카드: " + id);
    showLCD("ALREADY REG", id);
  }
  else if (uidCount >= MAX_UID) {
    Serial.println("[REG] 목록이 가득 참 (최대 " + String(MAX_UID) + ")");
    showLCD("LIST FULL", "Max " + String(MAX_UID));
  }
  else {
    registeredUID[uidCount++] = id;
    Serial.println("[REG] 등록 완료: " + id + " (총 " + String(uidCount) + "개)");
    showLCD("REGISTERED", id);
    setLED(true, false);
  }
}

// 삭제 (뒤의 항목을 앞으로 당김)
void deleteUID(String id) {
  int idx = findUID(id);
  if (idx < 0) {
    Serial.println("[DEL] 목록에 없는 카드: " + id);
    showLCD("NOT IN LIST", id);
    return;
  }
  for (int i = idx; i < uidCount - 1; i++) registeredUID[i] = registeredUID[i + 1];
  uidCount--;
  Serial.println("[DEL] 삭제 완료: " + id + " (총 " + String(uidCount) + "개)");
  showLCD("DELETED", id);
  setLED(false, true);
}

// ===== [시험 수정 구간: 명령 처리] =====
// 시리얼 명령 처리
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;
  if (cmd == "REG") {
    mode = MODE_REG; modeStart = millis();
    Serial.println("[REG] 등록할 카드를 대세요 (" + String(REG_TIMEOUT / 1000) + "초)");
    showLCD("REG MODE", "Tap a card...");
  }
  else if (cmd == "DEL") {
    mode = MODE_DEL; modeStart = millis();
    Serial.println("[DEL] 삭제할 카드를 대세요 (" + String(REG_TIMEOUT / 1000) + "초)");
    showLCD("DELETE MODE", "Tap a card...");
  }
  else if (cmd == "LIST") {
    Serial.println("등록 목록 (" + String(uidCount) + "개)");
    for (int i = 0; i < uidCount; i++) Serial.println("  " + String(i + 1) + ") " + registeredUID[i]);
  }
  else if (cmd == "CLEAR") {
    uidCount = 0;
    Serial.println("등록 목록 전체 삭제");
    showIdle();
  }
  else if (cmd == "CANCEL") {
    mode = MODE_CHECK;
    Serial.println("모드 취소 → 판별 모드");
    showIdle();
  }
  else {
    Serial.println("명령: REG / DEL / LIST / CLEAR / CANCEL");
  }
}
// ===== [명령 처리 끝] =====

// 1회 실행: 초기화
void setup() {
  Serial.begin(115200);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  setLED(false, false);
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.init();
  lcd.backlight();
  showIdle();
  Serial.println();
  Serial.println("NFC 등록/판별 시작. 명령: REG / DEL / LIST / CLEAR / CANCEL");
}

// 반복: 명령 → 모드 시간 초과 → 결과 표시 시간 → 태그 처리
void loop() {
  if (Serial.available()) handleCommand(Serial.readStringUntil('\n'));

  // 등록/삭제 모드 시간 초과
  if (mode != MODE_CHECK && millis() - modeStart >= REG_TIMEOUT) {
    mode = MODE_CHECK;
    Serial.println("시간 초과 → 판별 모드");
    showIdle();
  }

  // 결과 표시 끝 → 대기 화면
  if (showingResult && millis() - resultTime >= HOLD_MS) {
    showingResult = false;
    if (mode == MODE_CHECK) showIdle();
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String tagID = getTagID();
  mfrc522.PICC_HaltA();

  Serial.println("------------------------------------------------");
  Serial.println("UID : " + tagID);

  if (mode == MODE_REG) {
    addUID(tagID);
    mode = MODE_CHECK;
  }
  else if (mode == MODE_DEL) {
    deleteUID(tagID);
    mode = MODE_CHECK;
  }
  else if (findUID(tagID) >= 0) {
    Serial.println("ACCESS GRANTED");
    showLCD("ACCESS GRANTED", "UID:" + tagID);
    setLED(true, false);
  }
  else {
    Serial.println("ACCESS DENIED");
    showLCD("ACCESS DENIED", "UID:" + tagID);
    setLED(false, true);
  }
  resultTime = millis();
  showingResult = true;
}
