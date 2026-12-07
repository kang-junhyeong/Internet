// ================================================================
// 코드명   : CH10_I2C_LCD_C
// 용도     : BH1750 조도 raw Wire → LCD 출력 (약 1초 주기)
// 원본     : CH10_I2C_LCD.ino 패턴 C
// 수정할곳 : BH1750_ADDR(0x23/0x5C), LCD주소
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: BH1750 조도 + LCD]
// 시험 키워드: "BH1750", "조도 LCD", "lux", "raw Wire"
//
// [1. INCLUDE]  #include <Wire.h>
//               #include <LiquidCrystal_I2C.h>
// [2. GLOBAL]   lcd 객체, #define BH1750_ADDR 0x23
// [3. FUNCTION] 없음
// [4. SETUP]    Wire.begin(); lcd.init(); lcd.backlight();
//               Power On 명령: Wire.write(0x01)
// [5. LOOP]     0x10 명령 → delay(180) → requestFrom(2) → lux 계산 → lcd.print
//
// [수정 조건] ADDR핀 HIGH: BH1750_ADDR 0x23 → 0x5C
// [추가 예시] LoRa 송신: loraSend(PEER_ADDR, String(lux,1));
// [주의] Wire.begin()은 LCD와 BH1750이 같은 I2C 버스 공유 — setup에서 1회만 호출
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define BH1750_ADDR 0x23 // [수정] ADDR핀 VCC → 0x5C
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  Wire.begin(); // SCL=D1, SDA=D2
  lcd.init();
  lcd.backlight();

  // BH1750 전원 ON
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x01);
  Wire.endTransmission();

  lcd.setCursor(0, 0);
  lcd.print("BH1750 Lux Meter");
}

void loop() {
  // 측정 명령
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10); // Continuously H-Resolution Mode
  Wire.endTransmission();
  delay(180);

  // 2바이트 읽기
  Wire.requestFrom(BH1750_ADDR, 2);
  if (Wire.available() == 2) {
    int   hi  = Wire.read();
    int   lo  = Wire.read();
    float lux = (hi * 256 + lo) / 1.2;

    lcd.setCursor(0, 1);
    lcd.print("Lux: ");
    lcd.print(lux, 1);
    lcd.print("    "); // 이전 자리수 지우기

    Serial.print("조도: "); Serial.print(lux, 1); Serial.println(" lx");
  }

  delay(820);
}
