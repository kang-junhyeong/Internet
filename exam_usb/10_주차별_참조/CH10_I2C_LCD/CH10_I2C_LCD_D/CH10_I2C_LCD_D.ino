// ================================================================
// 코드명   : CH10_I2C_LCD_D
// 용도     : Ticker 1초 주기 count++ → LCD 갱신 (플래그 방식)
// 원본     : CH10_I2C_LCD.ino 패턴 D
// 수정할곳 : ticker.attach(1.0) 주기, LCD주소
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: Ticker 카운터 + LCD 플래그 방식]
// 시험 키워드: "Ticker", "1초마다", "count LCD", "플래그"
//
// [1. INCLUDE]  #include <Ticker.h>
//               #include <LiquidCrystal_I2C.h>
// [2. GLOBAL]   lcd, Ticker ticker, volatile bool tickFlag, int count
// [3. FUNCTION] void onTick() { tickFlag = true; }
//               // [주의] 콜백 안에서 lcd.print 직접 금지
// [4. SETUP]    lcd.init(); lcd.backlight();
//               ticker.attach(1.0, onTick);  — [수정] 주기(초)
// [5. LOOP]     if (tickFlag) { tickFlag=false; count++; lcd 갱신; }
//
// [수정 조건] 주기 2초: ticker.attach(2.0, onTick)
//             ms 단위: ticker.attach_ms(500, onTick)
// [추가 예시] 카운트 대신 센서값:
//   count++ 제거 → float t = dht.readTemperature(); lcd.print(String(t,1));
// [주의] volatile bool tickFlag — ISR과 loop 공유 변수는 반드시 volatile
//        Ticker 콜백에서 lcd·Wire·Serial 금지 → 플래그만 세트
// ============================================================

#include <Ticker.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);
// ===== [수정 구간 끝] =====

Ticker   ticker;
volatile bool tickFlag = false; // ISR → loop 신호 플래그
int count = 0;

void onTick() {
  tickFlag = true; // ISR: 플래그만 세움 (Serial·LCD 호출 금지)
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Counter:");

  ticker.attach(1.0, onTick); // 1초마다 onTick 호출
}

void loop() {
  if (tickFlag) {
    tickFlag = false;
    count++;

    lcd.setCursor(0, 1);
    lcd.print("Count: ");
    lcd.print(count);
    lcd.print("   "); // 자리수 변화 시 잔상 제거

    Serial.println("Count: " + String(count));
  }
}
