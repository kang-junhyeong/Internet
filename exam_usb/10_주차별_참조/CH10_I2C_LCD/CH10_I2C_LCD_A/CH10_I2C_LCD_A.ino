// ================================================================
// 코드명   : CH10_I2C_LCD_A
// 용도     : 시리얼 입력 "열 행 문자열" (0-based) → LCD 지정 위치 출력
// 원본     : CH10_I2C_LCD.ino 패턴 A
// 수정할곳 : LCD 주소(0x27/0x3F), setup 초기 메시지
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: I2C LCD 시리얼 입력 출력]
// 시험 키워드: "시리얼 입력 LCD 출력", "열 행 문자열", "setCursor"
//
// [1. INCLUDE]  #include <LiquidCrystal_I2C.h>  — [필수]
// [2. GLOBAL]   LiquidCrystal_I2C lcd(0x27, 16, 2);  — [수정] 주소 0x27/0x3F
// [3. FUNCTION] 없음
// [4. SETUP]    lcd.init(); lcd.backlight();  — [필수]
// [5. LOOP]     Serial.readStringUntil('\n') → 파싱 → lcd.setCursor → lcd.print
//
// [결합] LoRa 수신값 LCD 출력:
//   수신 성공 조건문 내부에 → lcd.clear(); lcd.setCursor(0,0); lcd.print(loraData);
// [주의] col=0~15, row=0~1 (0-based). 범위 초과 시 0으로 클리핑
// ============================================================

// ===== [시험 수정 구간] =====
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2); // [수정] 주소 0x27, 안 되면 0x3F
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Serial LCD Ready");
  Serial.println("입력 형식: 열 행 문자열");
  Serial.println("예시: 0 0 Hello World");
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() == 0) return;

    // "열 행 문자열" 파싱
    int firstSpace  = input.indexOf(' ');
    if (firstSpace < 0) { Serial.println("형식 오류"); return; }

    int secondSpace = input.indexOf(' ', firstSpace + 1);
    if (secondSpace < 0) { Serial.println("형식 오류"); return; }

    int col  = input.substring(0, firstSpace).toInt();
    int row  = input.substring(firstSpace + 1, secondSpace).toInt();
    String text = input.substring(secondSpace + 1);

    // 범위 체크
    if (col < 0 || col > 15) col = 0;
    if (row < 0 || row > 1)  row = 0;

    lcd.setCursor(col, row);
    lcd.print(text);

    Serial.println("LCD (" + String(col) + "," + String(row) + "): " + text);
  }
}
