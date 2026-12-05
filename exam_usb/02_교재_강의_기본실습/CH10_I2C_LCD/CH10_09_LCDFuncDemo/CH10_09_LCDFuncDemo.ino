/*
 * ==================================================================
 * 코드명   : CH10_09_LCDFuncDemo
 * 분류     : [수업] 강의 p.18·21·22·24 / 교재 p.271~276 함수 예시 조각을 하나로 묶어 실행 가능하게 한 것
 * 구현 기능: setCursor(4,0)+print("KOREATECH"), write(97)↔print(97) 차이, scrollDisplayRight/Left,
 *            createChar(0,UpArrow)+write((byte)0) 를 순서대로 시연 (5단계 반복)
 * 장/주차  : 10장 I2C / 11주
 * 출처     : original_code/CH10/CH10-09_LCDFuncSnippets_lec.txt, CH10-09_LCDFuncSnippets_book.txt
 * 준비 부품: NodeMCU 1, I2C 16x2 문자 LCD 1
 * 라이브러리: LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  : LCD GND-GND, VCC-3V, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps (현재 단계 설명 출력)
 * 입력 예시: (없음)
 * 예상 출력: ①"    KOREATECH" ②"    a"(write 97) ③"    97"(print 97) ④스크롤 오른쪽 4칸/왼쪽 6칸 ⑤"Up:↑"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 단계 간 대기 시간
 * 원본 대비: 원본은 단독 컴파일 불가한 조각 → setup/loop 와 단계 구분 delay 를 붙여 조립.
 *            각 함수 호출 자체(인자·순서)는 원문 예시 그대로. 2행 "12345" 는 강의 p.22 그림 재현용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h> //LiquidCrystal_I2C 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD 주소를 0x27로 설정하고, 16x2 크기의 디스플레이를 사용
const unsigned long STEP_DELAY = 2000; // 단계 사이 대기(ms)
// ===== [수정 구간 끝] =====

byte UpArrow[] = { // 16진수로 표현하면 0x04,0x0e,0x1f,0x04,0x04,0x04,0x04,0x04
  0b00100,
  0b01110,
  0b11111,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100};

// LCD 초기화, 사용자 정의문자 등록
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, UpArrow); // 위쪽 화살표를 정의문자 ID 0에 할당하는 경우
}

// 함수 예시를 단계별로 반복 시연
void loop() {
  int i;

  // ① setCursor / print (강의 p.21)
  Serial.println("1) setCursor(4,0) + print(\"KOREATECH\")");
  lcd.clear();
  lcd.setCursor(4, 0);            // 커서가 1행 열 4에 위치
  String dispMsg = "KOREATECH";
  lcd.print(dispMsg);             // (4,0)부터 KOREATECH 출력, 커서는 (13,0)
  delay(STEP_DELAY);

  // ② write(97) → 문자 'a' (교재 p.274)
  Serial.println("2) write(97) -> 'a'");
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.write(97);                  // 97에 해당하는 문자 a 출력
  delay(STEP_DELAY);

  // ③ print(97) → 문자열 "97" (교재 p.274)
  Serial.println("3) print(97) -> \"97\"");
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print(97);                  // 문자열 97 출력
  delay(STEP_DELAY);

  // ④ scrollDisplayRight / Left (강의 p.22) — 두 줄이 함께 이동
  Serial.println("4) scrollDisplayRight x4, scrollDisplayLeft x6");
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("KOREATECH");
  lcd.setCursor(0, 1);
  lcd.print("12345");
  delay(1000);
  for (i = 0; i < 4; i++) {
    lcd.scrollDisplayRight();     // 오른쪽으로 1칸
    delay(400);
  }
  delay(1000);
  for (i = 0; i < 6; i++) {
    lcd.scrollDisplayLeft();      // 왼쪽으로 1칸
    delay(400);
  }
  delay(STEP_DELAY);

  // ⑤ 사용자 정의문자 출력 (강의 p.24)
  Serial.println("5) write((byte)0) -> UpArrow");
  lcd.clear();                    // clear() 는 스크롤 위치도 원래대로 되돌림
  lcd.print("Up:");
  lcd.write((byte)0);             // 정의문자 ID 0 출력 — (byte)를 꼭 붙임
  delay(STEP_DELAY);
}
