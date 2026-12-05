/*
 * ==================================================================
 * 코드명   : CH10_X01_I2CScanner_LCDCheck
 * 분류     : [자체] 교재 실험 10-1 스캐너 응용 (장치 이름 표시 + LCD 주소 판별)
 * 구현 기능: I2C 주소 1~126 스캔 → 0x27/0x3F 이면 "LCD 0x27 found", 0x23/0x5C 이면 "BH1750 ... found" 출력.
 *            LCD 가 발견되면 그 주소로 LCD 를 열어 "LCD addr 0x27" 를 직접 표시(배선·주소 동시 확인).
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 자체 제작 (기반: original_code/CH10/CH10-01_I2CScanner_book.txt)
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD 1, (BH1750FVI 1 — 선택)
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  : 모든 I2C 장치 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND (BH1750 ADD-GND)
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력:  - 장치 발견 : 0x23  (BH1750 found, ADD=GND)
 *             - 장치 발견 : 0x27  (LCD 0x27 found)
 *            ==> 발견 된 I2C 장치 :2  /  ==> 다른 스케치에서 LiquidCrystal_I2C lcd(0x27, 16, 2); 사용
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 스캔 주기
 * 원본 대비: (자체) 장치 이름 판별 함수 deviceName() 과 LCD 자동 표시 추가.
 *            ★ LCD 주소 대처법: PCF8574 백팩 = 0x27(교재), PCF8574A 백팩 = 0x3F.
 *              LCD 에 아무것도 안 나오면 ① 이 스케치로 주소 확인 ② 다른 스케치의
 *              LiquidCrystal_I2C lcd(0x27, ...) 의 0x27 을 찾은 주소로 바꿈 ③ 그래도 안 보이면 명암 가변저항 조정.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
const unsigned long SCAN_INTERVAL = 5000; // 재스캔 주기(ms)
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd27(0x27, 16, 2); // 0x27 LCD 용 인스턴스
LiquidCrystal_I2C lcd3F(0x3F, 16, 2); // 0x3F LCD 용 인스턴스
boolean lcdShown = false;             // LCD 에 주소를 이미 표시했는지

// 주소로 장치 이름 추정 (자료 기준 장치만)
String deviceName(int address) {
  if (address == 0x27) return "LCD 0x27 found";
  if (address == 0x3F) return "LCD 0x3F found";
  if (address == 0x23) return "BH1750 found, ADD=GND";
  if (address == 0x5C) return "BH1750 found, ADD=VCC";
  return "unknown device";
}

// 시리얼·I2C 시작
void setup() {
  Wire.begin();         // I2C 객체 시작
  Serial.begin(115200); // 통신속도 설정
  Serial.println("\nI2C Scanner + LCD Check");
}

// 스캔하여 장치 이름 출력, LCD 발견 시 LCD 에 주소 표시
void loop() {
  Serial.println("\nI2C 장치 스캔 중 ...");
  int deviceCount = 0;  // 발견한 장치 수
  int lcdAddress = 0;   // 발견한 LCD 주소(0=없음)

  for (int address = 1; address < 127; address++) {
    Wire.beginTransmission(address);   // 장치와 통신 시작
    if (Wire.endTransmission() == 0) { // 응답(ACK) 확인
      Serial.print(" - 장치 발견 : 0x");
      if (address < 0x10) Serial.print("0");
      Serial.print(address, HEX);
      Serial.println("  (" + deviceName(address) + ")");
      deviceCount++;
      if (address == 0x27 || address == 0x3F) lcdAddress = address;
    }
    delay(5);
  }

  if (deviceCount == 0) {
    Serial.println(" I2C 장치 없음 → SDA=D2, SCL=D1, 3V, GND 배선 확인\n");
  } else {
    Serial.print(" ==> 발견 된 I2C 장치 :");
    Serial.println(deviceCount);
  }

  if (lcdAddress == 0) {
    Serial.println(" ==> LCD(0x27/0x3F) 없음");
  } else {
    Serial.print(" ==> 다른 스케치에서 LiquidCrystal_I2C lcd(0x");
    Serial.print(lcdAddress, HEX);
    Serial.println(", 16, 2); 사용");
    if (!lcdShown) { // LCD 에 한 번만 표시
      if (lcdAddress == 0x27) {
        lcd27.init(); lcd27.backlight();
        lcd27.print("LCD addr 0x27"); lcd27.setCursor(0, 1); lcd27.print("I2C OK");
      } else {
        lcd3F.init(); lcd3F.backlight();
        lcd3F.print("LCD addr 0x3F"); lcd3F.setCursor(0, 1); lcd3F.print("I2C OK");
      }
      lcdShown = true;
    }
  }
  delay(SCAN_INTERVAL);
}
