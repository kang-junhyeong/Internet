// ================================================================
// 코드명   : CH10_I2C_LCD_B
// 용도     : DHT22 온습도 2초 주기 갱신 → LCD 1행=온도 2행=습도
// 원본     : CH10_I2C_LCD.ino 패턴 B
// 수정할곳 : DHTPin(13→12), interval(2000), LCD주소
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: DHT22 + LCD 주기 갱신]
// 시험 키워드: "DHT22 LCD", "온습도 주기 갱신", "interval"
//
// [1. INCLUDE]  #include <LiquidCrystal_I2C.h>
//               #include "DHT.h"
// [2. GLOBAL]   lcd 객체, DHTPin, dht 객체, prevMillis, interval
// [3. FUNCTION] 없음
// [4. SETUP]    lcd.init() + lcd.backlight() + dht.begin()  — [필수]
// [5. LOOP]     millis 비교 → dht.read → lcd.clear + setCursor + print
//
// [수정 조건] DHT 핀 D6: DHTPin = 12  / 주기 5초: interval = 5000
// [추가 예시] LoRa 송신:
//   loraSend(PEER_ADDR, String(t,1) + "," + String(h,1));
// [주의] DHT22 최소 2초 주기 — interval < 2000 금지
// ============================================================

#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
const int DHTPin = 13; // D7 (GPIO13) — [수정] D6=12
#define DHTType DHT22
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
unsigned long prevMillis = 0;
const long    interval   = 2000;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  pinMode(DHTPin, INPUT);
  dht.begin();
  lcd.setCursor(0, 0);
  lcd.print("DHT22 Init...");
}

void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error!");
      Serial.println("DHT 센서 읽기 실패 !");
      return;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(t, 1);
    lcd.print(" C");

    lcd.setCursor(0, 1);
    lcd.print("Humi: ");
    lcd.print(h, 1);
    lcd.print(" %");

    Serial.print("온도: "); Serial.print(t); Serial.print(" °C  습도: ");
    Serial.print(h); Serial.println(" %");
  }
}
