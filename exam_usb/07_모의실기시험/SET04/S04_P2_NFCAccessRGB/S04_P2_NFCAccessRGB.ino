/*
 * ==================================================================
 * 코드명   : S04_P2_NFCAccessRGB
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET04 문제 2
 * 구현 기능: RFID/NFC 출입 판별
 *            ① 태그 UID 를 "UID : 97 70 5A D3" 형식(2자리 대문자 HEX, 공백 구분)으로 출력
 *            ② 등록 UID 면 초록 LED 2초 + "ACCESS GRANTED", 미등록이면 빨강 LED 2초 + "ACCESS DENIED"
 *            ③ 미등록 카드 연속 3회 → "ALARM!" + 빨강 LED 0.2초 간격 5회 깜빡 (등록 카드 성공 시 연속 횟수 0)
 *            ④ 시리얼 add → 다음 태그 등록 / del → 다음 태그 삭제 / list → 목록 출력 (대기 중 파랑 LED)
 * 장/주차  : 11장 SPI·RFID(NFC) / 11주 + 4장 RGB LED
 * 출처     : 자체 작성 — SET04/PROBLEM.md. MFRC522 사용법 교재 실험 11-1·11-2(PICC_IsNewCardPresent/ReadCardSerial),
 *            구조 참고 02_.../CH11_SPI_NFC/_EXTRA_자체제작/CH11_X02_RegisteredCard_RGB
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 카드/태그 2개 이상, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V3, GND-GND
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (카드 태깅) / add / del / list
 * 예상 출력: UID : 97 70 5A D3
 *            ACCESS GRANTED
 *            UID : 0A 7F 03 D3
 *            ACCESS DENIED (1/3)  →  … (3/3) → ALARM!
 *            add  → [등록 대기] 등록할 카드를 대세요  → (태깅) [등록 완료] 0A7F03D3 (총 3개)
 *            list → [목록] 1) 97705AD3  2) 76F6E01F ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → registeredUID[] 목록(먼저 카드 태깅해서 UID 확인), uidCount, 핀, 시간
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SPI.h>
#include <MFRC522.h>

// ===== [시험 수정 구간] =====
#define RST_PIN  16          // D0
#define SS_PIN   15          // D8
#define RED_PIN   D1
#define GREEN_PIN D2
#define BLUE_PIN  D3
#define LED_ON  HIGH         // 캐소드 공통
#define LED_OFF LOW
const unsigned long HOLD_MS = 2000;        // 결과 LED 유지(ms)
const int ALARM_LIMIT = 3;                 // 연속 거부 횟수 → 알람
const int MAX_UID = 10;
String registeredUID[MAX_UID] = {"97705AD3", "76F6E01F"};   // 공백 없는 대문자 HEX
int uidCount = 2;                          // 위 목록 개수
// ===== [수정 구간 끝] =====

MFRC522 mfrc522(SS_PIN, RST_PIN);
int deniedCount = 0;             // 연속 거부 횟수
int waitMode = 0;                // 0=일반, 1=등록 대기, 2=삭제 대기
unsigned long ledOnTime = 0;
boolean ledActive = false;

// RGB LED 표시
void RGBLED_Display(int r, int g, int b) {
  digitalWrite(RED_PIN, r ? LED_ON : LED_OFF);
  digitalWrite(GREEN_PIN, g ? LED_ON : LED_OFF);
  digitalWrite(BLUE_PIN, b ? LED_ON : LED_OFF);
}

// UID → 공백 없는 문자열 "97705AD3"
String getUidString() {
  String s = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) s += "0";
    s += String(mfrc522.uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// UID → 출력용 "97 70 5A D3"
String getUidPretty() {
  String s = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (i > 0) s += " ";
    if (mfrc522.uid.uidByte[i] < 0x10) s += "0";
    s += String(mfrc522.uid.uidByte[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// 등록 목록 위치 (없으면 -1)
int findUID(String uid) {
  for (int i = 0; i < uidCount; i++) {
    if (registeredUID[i] == uid) return i;
  }
  return -1;
}

// 목록 출력
void printList() {
  Serial.print("[목록]");
  for (int i = 0; i < uidCount; i++) Serial.print(" " + String(i + 1) + ") " + registeredUID[i]);
  Serial.println(" (총 " + String(uidCount) + "개)");
}

// 알람: 빨강 0.2초 간격 5회
void alarmBlink() {
  Serial.println("ALARM!");
  for (int i = 0; i < 5; i++) {
    RGBLED_Display(1, 0, 0);
    delay(200);
    RGBLED_Display(0, 0, 0);
    delay(200);
  }
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGBLED_Display(0, 0, 0);
  delay(200);
  Serial.println();
  Serial.println("카드를 대세요 (명령: add / del / list)");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "add") { waitMode = 1; RGBLED_Display(0, 0, 1); Serial.println("[등록 대기] 등록할 카드를 대세요"); }
    else if (cmd == "del") { waitMode = 2; RGBLED_Display(0, 0, 1); Serial.println("[삭제 대기] 삭제할 카드를 대세요"); }
    else if (cmd == "list") printList();
    else if (cmd.length() > 0) Serial.println("알 수 없는 명령: " + cmd);
  }

  // 2) 결과 LED 2초 후 끄기
  if (ledActive && millis() - ledOnTime >= HOLD_MS) {
    RGBLED_Display(0, 0, 0);
    ledActive = false;
  }

  // 3) 카드 읽기
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String uid = getUidString();
  Serial.println("UID : " + getUidPretty());
  mfrc522.PICC_HaltA();

  // 3-1) 등록/삭제 대기 중
  if (waitMode == 1) {
    waitMode = 0;
    RGBLED_Display(0, 0, 0);
    if (findUID(uid) >= 0) Serial.println("[등록 실패] 이미 등록됨");
    else if (uidCount >= MAX_UID) Serial.println("[등록 실패] 공간 없음");
    else { registeredUID[uidCount++] = uid; Serial.println("[등록 완료] " + uid + " (총 " + String(uidCount) + "개)"); }
    return;
  }
  if (waitMode == 2) {
    waitMode = 0;
    RGBLED_Display(0, 0, 0);
    int idx = findUID(uid);
    if (idx < 0) Serial.println("[삭제 실패] 등록되지 않은 카드");
    else {
      for (int i = idx; i < uidCount - 1; i++) registeredUID[i] = registeredUID[i + 1];   // 한 칸씩 당기기
      uidCount--;
      Serial.println("[삭제 완료] " + uid + " (총 " + String(uidCount) + "개)");
    }
    return;
  }

  // 3-2) 출입 판별
  if (findUID(uid) >= 0) {
    deniedCount = 0;
    Serial.println("ACCESS GRANTED");
    RGBLED_Display(0, 1, 0);
    ledOnTime = millis();
    ledActive = true;
  } else {
    deniedCount++;
    Serial.println("ACCESS DENIED (" + String(deniedCount) + "/" + String(ALARM_LIMIT) + ")");
    if (deniedCount >= ALARM_LIMIT) {
      deniedCount = 0;
      ledActive = false;
      alarmBlink();
    } else {
      RGBLED_Display(1, 0, 0);
      ledOnTime = millis();
      ledActive = true;
    }
  }
}
