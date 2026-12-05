/*
 * ==================================================================
 * 코드명   : CH10_X05_LuxThreshold_LCD
 * 분류     : [자체] 조도 임계값 판정 + LCD 메시지
 * 구현 기능: BH1750 조도를 1초마다 읽어 lux < 100 이면 LCD 2행에 "DARK", 이상이면 "BRIGHT" 표시.
 *            DARK 일 때 LED(기본: 온보드 D4) 켜기. 상태가 바뀔 때만 시리얼에 알림.
 * 장/주차  : 10장 I2C (+4장 디지털출력) / 11주
 * 출처     : 자체 제작 (조도 읽기는 original_code/CH10/CH10-02 방식: write(0x10) → requestFrom(0x23,2) → /1.2)
 * 준비 부품: NodeMCU 1, BH1750FVI 1, I2C 16x2 LCD 1, (외부 LED+220Ω — 선택)
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : 센서·LCD 공통 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND, 센서 ADD-GND
 *            LED: 온보드 D4(GPIO2, 부논리 LOW=ON). 외부 LED 는 D5 → LED_PIN D5, LED_ON HIGH 로 변경
 * 시리얼   : 115200 bps
 * 입력 예시: (없음, 센서를 손으로 가려 보기)
 * 예상 출력: LCD 1행 "lux : 45.83" / 2행 "DARK" , 시리얼 "상태 변경 -> DARK (45.83 lx)"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DARK_LIMIT, 메시지, LED 핀/논리, 주기
 * 원본 대비: (자체) 경계에서 깜빡임 방지용 HYSTERESIS(기본 10 lx) 사용 — 0 으로 하면 단순 비교.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소
byte lightSensorAddress = 0x23;      // 조도센서 주소(ADD=GND)
byte lightSensorCmd = 0x10;          // continuously H-resolution mode
const float DARK_LIMIT = 100.0;      // 이 값 미만이면 DARK
const float HYSTERESIS = 10.0;       // DARK→BRIGHT 는 DARK_LIMIT+HYSTERESIS 이상일 때
String darkMsg = "DARK";             // 어두울 때 메시지
String brightMsg = "BRIGHT";         // 밝을 때 메시지
#define LED_PIN D4                   // 온보드 LED (외부 LED 면 D5)
#define LED_ON  LOW                  // 온보드 LED 는 부논리 (외부 LED 면 HIGH)
#define LED_OFF HIGH
const unsigned long INTERVAL = 1000; // 측정 주기
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;
boolean isDark = false;   // 현재 상태
boolean firstRun = true;  // 첫 판정 여부

// 문자열을 16칸이 될 때까지 공백으로 채움
String pad16(String s) {
  while (s.length() < 16) s += " ";
  return s;
}

// 조도 읽기 (실패 시 -1)
float readLux() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);
  Wire.endTransmission();
  if (Wire.requestFrom(lightSensorAddress, (byte)2) < 2) return -1;
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;
}

// 초기화
void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LED_OFF);
  lcd.init();
  lcd.backlight();
  lcd.print("Lux Threshold");
}

// 조도 판정 → LCD·LED 갱신
void loop() {
  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  float lux = readLux();
  if (lux < 0) {
    lcd.setCursor(0, 0); lcd.print(pad16("sensor error"));
    Serial.println("조도센서 응답 없음");
    return;
  }

  boolean newDark;
  if (isDark) newDark = (lux < DARK_LIMIT + HYSTERESIS); // 어두운 상태 유지 조건
  else        newDark = (lux < DARK_LIMIT);              // 어두워지는 조건

  lcd.setCursor(0, 0);
  lcd.print(pad16("lux : " + String(lux, 2)));

  if (newDark != isDark || firstRun) { // 상태가 바뀔 때만 2행·LED 갱신
    isDark = newDark;
    firstRun = false;
    lcd.setCursor(0, 1);
    lcd.print(pad16(isDark ? darkMsg : brightMsg));
    digitalWrite(LED_PIN, isDark ? LED_ON : LED_OFF);
    Serial.println("상태 변경 -> " + (isDark ? darkMsg : brightMsg) + " (" + String(lux, 2) + " lx)");
  }
}
