/*
 * ==================================================================
 * 코드명   : C3_07_NFC_CardFunctions
 * 분류     : [자체] RC522 + I2C LCD + DHT22 + LED 결합 (카드마다 다른 기능)
 * 구현 기능: 카드 A → LED 토글(ON↔OFF), LCD "CARD A" / "LED ON"
 *            카드 B → DHT22 온도·습도를 읽어 LCD "CARD B TEMP" / "24.5C 40.1%"
 *            카드 C → LCD 지우기(lcd.clear) 후 "LCD CLEARED" 1초 표시 뒤 빈 화면
 *            그 외 → LCD "UNKNOWN CARD" / UID
 *            시험장에서는 카드 UID 를 미리 모르므로 시리얼 SETA / SETB / SETC 입력 후 카드를 대면
 *            그 카드를 A/B/C 로 지정(LIST 로 확인). 코드의 CARD_A/B/C 초기값을 바꿔 둬도 됨.
 * 장/주차  : 11장 SPI + 10장 I2C + 6장 DHT22 + 4장 LED / 11주
 * 출처     : 자체 제작 (UID: original_code/CH11/CH11-02, DHT: CH15-02 교재판, LCD: CH10-04)
 * 준비 부품: NodeMCU 1, RFID-RC522 1, I2C 16x2 LCD 1, DHT22 1, LED 1 + 220Ω, MIFARE 카드 3장
 * 라이브러리: SPI, MFRC522, Wire, LiquidCrystal I2C, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : RC522 SDA(SS)-D8, SCK-D5, MOSI-D7, MISO-D6, RST-D0, 3.3V-3V, GND-GND
 *            LCD SDA-D2, SCL-D1, VCC-VU(5V), GND
 *            DHT22 DATA-D4(GPIO2) ★ 교재 표준 D7 은 RC522 MOSI 와 충돌 → D4 로 이동
 *                  (D4 는 온보드 LED 와 같은 핀: 측정 순간 온보드 LED 가 살짝 깜빡일 수 있음 — 정상)
 *            LED  : 3V ─ 220Ω ─ LED(+ → -) ─ D3(GPIO0)  (LOW=켜짐, 부팅 스트래핑 핀이라 부논리 배선)
 *            ★ 핀 예산: RC522 D0,D5~D8 / LCD D1,D2 / DHT D4 / LED D3 → 디지털 핀 전부 사용, A0 만 남음.
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: SETA → (카드1)   SETB → (카드2)   SETC → (카드3)   LIST   → 이후 카드1/2/3 을 번갈아 댐
 * 예상 출력: [SET] CARD A = 97705AD3
 *            UID : 97705AD3 → CARD A : LED ON        LCD "CARD A" / "LED ON"
 *            UID : 76F6E01F → CARD B : 24.5C 40.1%   LCD "CARD B TEMP" / "24.5C  40.1%"
 *            UID : A7F3D3   → CARD C : LCD CLEAR
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → CARD_A/B/C, 핀, LED 논리 / [시험 수정 구간: 카드별 기능] → 기능 교체
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define RST_PIN  16                  // D0
#define SS_PIN   15                  // D8
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소
const int DHTPin = 2;                // D4(GPIO2) — D7 은 RC522 MOSI 라 사용 불가
#define DHTType DHT22
const int ledPin = D3;               // 카드 A 로 토글할 LED
const int LED_ON  = LOW;             // 3V-저항-LED-핀 배선 → LOW 가 켜짐 (핀→LED→GND 배선이면 HIGH)
const int LED_OFF = HIGH;
String CARD_A = "97705AD3";          // LED 토글 카드
String CARD_B = "76F6E01F";          // 온도 표시 카드
String CARD_C = "A7F3D3";            // LCD 지우기 카드
const bool ZERO_PAD = false;         // UID 0 채움 여부
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
DHT dht(DHTPin, DHTType);
boolean ledState = false;   // LED 상태 (true=켜짐)
char setTarget = ' ';       // SETA/SETB/SETC 대기 중인 대상 (' ' = 없음)
unsigned long clearTime = 0;// 카드 C: 메시지 표시 후 지울 시각
boolean pendingClear = false;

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

// 카드 지정 상태 출력
void listCards() {
  Serial.println("CARD A (LED 토글)  = " + CARD_A);
  Serial.println("CARD B (온도 표시) = " + CARD_B);
  Serial.println("CARD C (LCD 지움)  = " + CARD_C);
}

// 시리얼 명령: SETA / SETB / SETC / LIST
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd == "SETA" || cmd == "SETB" || cmd == "SETC") {
    setTarget = cmd.charAt(3);
    Serial.println("[SET] CARD " + String(setTarget) + " 로 지정할 카드를 대세요");
    showLCD("SET CARD " + String(setTarget), "Tap a card...");
  }
  else if (cmd == "LIST") listCards();
  else if (cmd.length() > 0) Serial.println("명령: SETA / SETB / SETC / LIST");
}

// ===== [시험 수정 구간: 카드별 기능] =====
// 카드 A: LED 토글
void cardA_Function() {
  ledState = !ledState;
  digitalWrite(ledPin, ledState ? LED_ON : LED_OFF);
  String s = ledState ? "LED ON" : "LED OFF";
  Serial.println("CARD A : " + s);
  showLCD("CARD A", s);
}

// 카드 B: 온도·습도 표시
void cardB_Function() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("CARD B : DHT 센서 값을 읽는데 실패 !");
    showLCD("CARD B TEMP", "DHT22 ERROR");
    return;
  }
  String s = String(t, 1) + "C  " + String(h, 1) + "%";
  Serial.println("CARD B : " + s);
  showLCD("CARD B TEMP", s);
}

// 카드 C: LCD 지우기 (확인 메시지 1초 후 빈 화면)
void cardC_Function() {
  Serial.println("CARD C : LCD CLEAR");
  lcd.clear();
  showLCD("LCD CLEARED", "");
  clearTime = millis();
  pendingClear = true;
}
// ===== [카드별 기능 끝] =====

// 1회 실행: 초기화
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LED_OFF);
  dht.begin();
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.init();
  lcd.backlight();
  showLCD("CARD FUNCTIONS", "A:LED B:T C:CLR");
  Serial.println();
  Serial.println("카드별 기능: A=LED 토글, B=온도 표시, C=LCD 지우기 (SETA/SETB/SETC 로 카드 지정)");
  listCards();
}

// 반복: 명령 처리 → 카드 C 지연 지우기 → 태그 판별
void loop() {
  if (Serial.available()) handleCommand(Serial.readStringUntil('\n'));

  if (pendingClear && millis() - clearTime >= 1000) {
    lcd.clear();
    pendingClear = false;
  }

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String tagID = getTagID();
  mfrc522.PICC_HaltA();
  Serial.println("UID : " + tagID);
  pendingClear = false;

  // 카드 지정 모드
  if (setTarget != ' ') {
    if (setTarget == 'A') CARD_A = tagID;
    else if (setTarget == 'B') CARD_B = tagID;
    else CARD_C = tagID;
    Serial.println("[SET] CARD " + String(setTarget) + " = " + tagID);
    showLCD("CARD " + String(setTarget) + " SET", tagID);
    setTarget = ' ';
    return;
  }

  if (tagID == CARD_A) cardA_Function();
  else if (tagID == CARD_B) cardB_Function();
  else if (tagID == CARD_C) cardC_Function();
  else {
    Serial.println("UNKNOWN CARD");
    showLCD("UNKNOWN CARD", tagID);
  }
}
