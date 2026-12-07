#include <LiquidCrystal_I2C.h>                     //LCD 라이브러리 삽입
int lcdColumns = 16;                               // 열의 수
int lcdRows = 2;                                   // 행의 수
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  // 인스턴스 생성
int numValue = 0;                                  //시작 숫자를 저장하는 변수 선언
String InitMessage = "Welcome I2C LCD";            // 초기메시지
String numDisplay = "";                            //“숫자 -->”를 표시하기 위하여 문자열 변수 선언
byte UpArrow[] = {                                 //8×5 위쪽 화살표 문자 생성
  0b00100,
  0b01110,
  0b11111,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100
};
byte DownArrow[] = {  //8×5 아래쪽 화살표 문자 생성
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b11111,
  0b01110,
  0b00100
};

void setup() {
  lcd.init();                    // lcd 초기화
  lcd.backlight();               // 백라이트 켜기
  lcd.print(InitMessage);        //초기메시지 문자열 출력
  lcd.createChar(0, UpArrow);    // 위쪽 화살표를 정의문자 ID 0에 할당
  lcd.createChar(1, DownArrow);  // 아래쪽 화살표를 정의문자 ID 1에 할당
}
void loop() {
  lcd.setCursor(0, 1);                    // 커서를 2행 1열로 이동
  numDisplay = (String)numValue + "-->";  // LCD에 표시할 문자열 생성
  lcd.print(numDisplay);                  // “숫자 -->”을 LCD에 표시
  if (numValue % 2) lcd.write((byte)1);   // 홀수이면 아래쪽 화살표 출력
  else lcd.write((byte)0);                // 짝수이면 위쪽 화살표 출력
  delay(1000);                            // 1초 지연
  if (++numValue == 101) {                // 값이 101이 되었는지 확인
    numValue = 0;                         // 값을 0으로 초기화
    lcd.setCursor(0, 1);                  // 커서를 2행 1열로 이동
    lcd.print("                ");                       //2행을 모두 지우기
  }
}