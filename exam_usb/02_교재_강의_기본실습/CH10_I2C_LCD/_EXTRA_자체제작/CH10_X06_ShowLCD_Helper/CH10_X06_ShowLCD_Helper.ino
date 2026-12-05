/*
 * ==================================================================
 * 코드명   : CH10_X06_ShowLCD_Helper
 * 분류     : [자체] 재사용 LCD 출력 함수 showLCD(line1, line2) 데모
 * 구현 기능: showLCD(String line1, String line2) — 두 줄을 16칸 공백 패딩/잘라서 한 번에 출력(clear 깜빡임 없음).
 *            showLCDAt(row, col, text) — 원하는 위치만 덮어쓰기. 데모: 1초마다 카운터·업타임 표시,
 *            시리얼로 "첫줄|둘째줄" 을 보내면 그대로 표시.
 * 장/주차  : 10장 I2C / 11주 (다른 장 스케치에 함수 복사해서 사용)
 * 출처     : 자체 제작 (LCD 사용법은 original_code/CH10/CH10-03, 패딩 아이디어는 공백 16개 지우기 원문)
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD 1
 * 라이브러리: LiquidCrystal I2C
 * 핀 연결  : LCD GND-GND, VCC-3V, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: Hello|World     (| 로 두 줄 구분, | 없으면 1행만 바꿈)
 * 예상 출력: LCD 1행 "Hello" / 2행 "World"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 데모 주기
 *            ★ 다른 스케치에 쓸 때: lcd 선언 + pad16() + showLCD() + showLCDAt() 4개만 복사
 * 원본 대비: (자체)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소 (안 되면 0x3F)
const unsigned long INTERVAL = 1000; // 데모 갱신 주기
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;
int counter = 0;
boolean demoMode = true;   // 시리얼 입력이 오면 false (입력 내용 유지)

// 문자열을 정확히 16칸으로 맞춤 (짧으면 공백 채움, 길면 자름)
String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 두 줄을 한 번에 출력 (이전 글자 잔상 없음)
void showLCD(String line1, String line2) {
  lcd.setCursor(0, 0);
  lcd.print(pad16(line1));
  lcd.setCursor(0, 1);
  lcd.print(pad16(line2));
}

// 지정 위치(row 0~1, col 0~15)에 문자열 출력 (줄 끝 넘는 부분은 자름)
void showLCDAt(int row, int col, String text) {
  if (row < 0 || row > 1 || col < 0 || col > 15) return;
  if ((int)text.length() > 16 - col) text = text.substring(0, 16 - col);
  lcd.setCursor(col, row);
  lcd.print(text);
}

// 초기화
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  showLCD("showLCD() demo", "ready");
  Serial.println();
  Serial.println("입력 예: Hello|World  (첫줄|둘째줄)");
}

// 데모 표시 + 시리얼 입력 처리
void loop() {
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    int bar = s.indexOf('|');
    if (bar >= 0) showLCD(s.substring(0, bar), s.substring(bar + 1)); // 두 줄
    else {
      lcd.setCursor(0, 0);
      lcd.print(pad16(s));                                            // 1행만
    }
    demoMode = false;
    Serial.println(" 표시: " + s);
  }

  if (demoMode && millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    counter++;
    showLCD("Count: " + String(counter), "Up " + String(millis() / 1000) + " s");
    showLCDAt(1, 13, "OK");  // 2행 14번째 칸에 덮어쓰기 예
  }
}
