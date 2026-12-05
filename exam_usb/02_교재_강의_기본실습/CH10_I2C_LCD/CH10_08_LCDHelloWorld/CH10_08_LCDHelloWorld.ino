/*
 * ==================================================================
 * 코드명   : CH10_08_LCDHelloWorld
 * 분류     : [수업] 강의 p.17 / 교재 그림 10.9 화면 속 예제 기반 (24행 이후 판독불가 → 닫는 괄호만 보완)
 * 구현 기능: I2C LCD 1행 1열에 "Hello, World!" 출력 — LCD 배선·주소 확인용 최소 코드
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.17, 교재 p.271 그림 10.9 (IDE 스크린샷, 파일명 ESP8266_I2C_LCD.ino)
 *            original_code/CH10/CH10-08_LCDHelloWorldIDE_lec.txt
 * 준비 부품: NodeMCU 1, I2C 16x2 문자 LCD 1
 * 라이브러리: LiquidCrystal I2C (Frank de Brabander 1.1.2)
 * 핀 연결  : LCD GND-GND, VCC-3V, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 사용 안 함
 * 입력 예시: (없음)
 * 예상 출력: LCD 1행 "Hello, World!"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소 (if you don't know your display address, run an I2C scanner sketch → CH10_01)
 * 원본 대비: 스크린샷이 23행에서 잘려 loop() 닫는 "}" 를 보완. 나머지 원문 그대로.
 *            ※ 화면이 켜졌는데 글자가 안 보이면 백팩의 파란 가변저항(명암) 조정.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
// set the LCD number of columns and rows
int lcdColumns = 16;
int lcdRows = 2;

// set LCD address, number of columns and rows
// if you don't know your display address, run an I2C scanner sketch
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);
// ===== [수정 구간 끝] =====

// LCD 초기화와 백라이트 켜기
void setup(){
  // initialize LCD
  lcd.init();
  // turn on LCD backlight
  lcd.backlight();
}

// 1행 1열에 Hello, World! 출력
void loop(){
  // set cursor to first column, first row
  lcd.setCursor(0, 0);
  // print message
  lcd.print("Hello, World!");
  delay(1000);
}   // ← 스크린샷 범위 밖이라 보완한 닫는 괄호
