/*
 * ==================================================================
 * 코드명   : CH10_05_LCDCustomChar
 * 분류     : [수업] 강의 [실습 4] / 교재 실험 10-5 기반
 * 구현 기능: 사용자 정의문자 ↑(ID 0), ↓(ID 1) 생성. 0~100 카운트, 짝수면 ↑ 홀수면 ↓ 표시 ("5-->↓")
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.38~40 [실습 4], 교재 p.285~286 (실험 10-5)
 *            original_code/CH10/CH10-05_LCDCustomChar_lec.txt, CH10-05_LCDCustomChar_book.txt
 * 준비 부품: NodeMCU 1, I2C 16x2 문자 LCD 1
 * 라이브러리: LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  : LCD GND-GND, VCC-3V, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 사용 안 함
 * 입력 예시: (없음)
 * 예상 출력: LCD 1행 "Welcome I2C LCD" / 2행 "0-->↑", "1-->↓", ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, 비트맵(https://omerk.github.io/lcdchargen/ 는 인터넷 필요 → 손으로 0b 작성)
 * 원본 대비: 강의판 그대로 (수정 없음). lcd.write((byte)n) 의 (byte) 반드시 유지(없으면 모호성 오류).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h>  //LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
int lcdColumns = 16; // 열의 수
int lcdRows = 2;     // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  // 인스턴스 생성
String InitMessage = "Welcome I2C LCD"; // 초기메시지
// ===== [수정 구간 끝] =====

int numValue = 0;      //시작 숫자를 저장하는 변수 선언
String numDisplay = ""; //"숫자 -->"를 표시하기 위하여 문자열 변수 선언

byte UpArrow[] = {  //8×5 위쪽 화살표 문자 생성 (16진수: 0x04,0x0e,0x1f,0x04,0x04,0x04,0x04,0x04)
  0b00100,
  0b01110,
  0b11111,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100};

byte DownArrow[] = { //8×5 아래쪽 화살표 문자 생성
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b11111,
  0b01110,
  0b00100};

// LCD 초기화, 사용자 정의문자 등록
void setup() {
  lcd.init();      // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); //초기메시지 문자열 출력
  lcd.createChar(0, UpArrow);   // 위쪽 화살표를 정의문자 ID 0에 할당
  lcd.createChar(1, DownArrow); // 아래쪽 화살표를 정의문자 ID 1에 할당
}

// 숫자와 화살표를 1초마다 갱신
void loop() {
  lcd.setCursor(0, 1); // 커서를 2행 1열로 이동
  numDisplay = (String)numValue + "-->"; // LCD에 표시할 문자열 생성
  lcd.print(numDisplay); // "숫자 -->"을 LCD에 표시

  if (numValue % 2) lcd.write((byte)1); // 홀수이면 아래쪽 화살표 출력
  else lcd.write((byte)0);              // 짝수이면 위쪽 화살표 출력

  delay(1000); // 1초 지연

  if (++numValue == 101) { // 값이 101이 되었는지 확인
    numValue = 0;          // 값을 0으로 초기화
    lcd.setCursor(0, 1);   // 커서를 2행 1열로 이동
    lcd.print("                "); //2행을 모두 지우기 (공백 16개)
  }
}
