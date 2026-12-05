/*
 * ==================================================================
 * 코드명   : CH10_03_LCDCounter
 * 분류     : [수업] 강의 [실습 2] / 교재 실험 10-3 기반
 * 구현 기능: I2C LCD 1행에 "Welcome I2C LCD", 2행에 0~100 을 1초마다 1씩 증가 표시(반복)
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.31~33 [실습 2], 교재 p.281~282 (실험 10-3)
 *            original_code/CH10/CH10-03_LCDCounter_lec.txt, CH10-03_LCDCounter_book.txt
 * 준비 부품: NodeMCU 1, I2C 16x2 문자 LCD 1 (주소 0x27)
 * 라이브러리: LiquidCrystal I2C (Frank de Brabander 1.1.2)
 * 핀 연결  : LCD GND-GND, VCC-3V(글자가 흐리면 백팩 가변저항 조정 / 5V 필요시 VU/VIN 핀), SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 사용 안 함
 * 입력 예시: (없음)
 * 예상 출력: LCD 1행 "Welcome I2C LCD" / 2행 0,1,2,...,100,0,...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소(0x27 안 되면 0x3F, CH10_01 스캐너로 확인)
 * 원본 대비: 강의판(int 변수) 구조 그대로. 교재판 voidsetup()/voidloop() 공백 누락은 해당 없음(강의판 사용).
 *            2행 지우기 공백 16개(교재 "공백 16개 임" 기준).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <LiquidCrystal_I2C.h>  //LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
int lcdColumns = 16; // 열의 수
int lcdRows = 2;     // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  // 인스턴스 생성 (주소 0x27, 안 되면 0x3F)
String InitMessage = "Welcome I2C LCD"; // 초기메시지
// ===== [수정 구간 끝] =====

int numValue = 0; //시작 숫자를 저장하는 변수 선언

// LCD 초기화 후 초기메시지 출력
void setup() {
  lcd.init();      // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); //초기메시지 문자열 출력
}

// 2행에 숫자를 1초마다 1씩 증가시켜 출력
void loop() {
  lcd.setCursor(0, 1);    // 커서를 2행 1열로 이동 (열, 행 순서!)
  lcd.print(numValue);    //값을 출력
  delay(1000);            // 1초 지연
  if (++numValue == 101) { // 값이 101이 되었는지 확인
    numValue = 0;          // 값을 0으로 초기화
    lcd.setCursor(0, 1);   // 커서를 2행 1열로 이동
    lcd.print("                "); //2행을 모두 지우기 (공백 16개)
  }
}
