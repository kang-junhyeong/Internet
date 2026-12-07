#include <LiquidCrystal_I2C.h>                     //LCD 라이브러리 삽입
int lcdColumns = 16;                               // 열의 수
int lcdRows = 2;                                   // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  // 인스턴스 생성
int numValue = 0;                                  //시작 숫자를 저장하는 변수 선언
String InitMessage = "Welcome I2C LCD";            // 초기메시지
void setup() {
  lcd.init();              // lcd 초기화
  lcd.backlight();         // 백라이트 켜기
  lcd.print(InitMessage);  //초기메시지 문자열 출력
}
void loop() {
  lcd.setCursor(0, 1);      // 커서를 2행 1열로 이동
  lcd.print(numValue);      //값을 출력
  delay(1000);              // 1초 지연
  if (++numValue == 101) {  // 값이 101이 되었는지 확인
    numValue = 0;           // 값을 0으로 초기화
    lcd.setCursor(0, 1);    // 커서를 2행 1열로 이동
    lcd.print("                ");         //2행을 모두 지우기
  }
}