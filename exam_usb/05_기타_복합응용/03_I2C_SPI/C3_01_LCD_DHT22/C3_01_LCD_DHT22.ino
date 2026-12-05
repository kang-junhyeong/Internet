/*
 * ==================================================================
 * 코드명   : C3_01_LCD_DHT22
 * 분류     : [자체] 6장 DHT22 + 10장 I2C LCD 결합 응용
 * 구현 기능: 2초마다 DHT22 온도·습도를 읽어 I2C LCD 1행 "Temp: 24.5 C", 2행 "Humi: 40.1 %" 표시,
 *            시리얼 모니터에도 같은 값 출력. 읽기 실패 시 LCD "DHT22 ERROR" 표시.
 * 장/주차  : 6장 아날로그/센서 + 10장 I2C / 6·11주
 * 출처     : 자체 제작 (DHT 부분: original_code/CH15/CH15-02 교재판 DHT 사용법,
 *            LCD 부분: original_code/CH10/CH10-04 lcd.init/backlight/setCursor/print)
 * 준비 부품: NodeMCU 1, DHT22 1, I2C 16x2 LCD(PCF8574, 0x27) 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : LCD SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-VU(5V) 또는 3V, GND-GND
 *            DHT22 +(VCC)-3V, OUT(DATA)-D7(GPIO13), -(GND)-GND
 *            ★ NFC(RC522) 를 함께 쓰지 않으므로 교재 표준 D7 유지.
 *              RC522 와 결합할 때는 D7=MOSI 충돌 → DHT 를 D4(GPIO2) 로 옮길 것 (C3_07 참고).
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (센서값 자동 측정)
 * 예상 출력: LCD  "Temp: 24.5 C    " / "Humi: 40.1 %    "
 *            시리얼 "T=24.5C H=40.1%"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, DHT 핀/타입, 측정 주기
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include "DHT.h"               // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int lcdColumns = 16;                 // 열의 수
const int lcdRows = 2;                     // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows); // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;                     // D7(GPIO13) DHT 센서 핀 (RC522 와 결합 시 2 = D4)
#define DHTType DHT22                      // DHT 타입 (DHT11 이면 DHT11)
const unsigned long INTERVAL = 2000;       // 측정 주기(ms) — DHT22 는 2초 이상 권장
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);  // DHT 객체 생성
unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수

// 문자열을 16칸이 될 때까지 공백으로 채움 (이전 글자 잔상 제거)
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

// 1회 실행: 시리얼, DHT, LCD 초기화
void setup() {
  Serial.begin(115200);  // 시리얼 모니터 통신속도
  dht.begin();           // DHT 센서 초기화
  lcd.init();            // LCD 초기화 (내부에서 Wire.begin(): SDA=D2, SCL=D1)
  lcd.backlight();       // 백라이트 켜기
  showLCD("DHT22 + LCD", "Measuring...");
  Serial.println();
  Serial.println("DHT22 온습도 → LCD 표시 시작");
}

// 반복: INTERVAL 마다 온습도 읽어 LCD/시리얼 출력
void loop() {
  if (millis() - lastTime >= INTERVAL) { // 주기 경과 확인
    lastTime = millis();                 // 현재시간을 이전시간에 저장

    float h = dht.readHumidity();        // 습도 읽기
    float t = dht.readTemperature();     // 온도 읽기(섭씨)
    if (isnan(h) || isnan(t)) {          // 읽기 실패 확인
      Serial.println("DHT 센서 값을 읽는데 실패 !");
      showLCD("DHT22 ERROR", "Check wiring D7");
      return;
    }

    showLCD("Temp: " + String(t, 1) + " C", "Humi: " + String(h, 1) + " %");
    Serial.println("T=" + String(t, 1) + "C H=" + String(h, 1) + "%");
  }
}
