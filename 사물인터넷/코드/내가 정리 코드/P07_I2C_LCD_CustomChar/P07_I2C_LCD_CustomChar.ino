// [전역]
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // 안 나오면 0x3F로 변경

byte UpArrow[8]   = {0b00100,0b01110,0b11111,0b00100,0b00100,0b00100,0b00100,0b00100};
byte DownArrow[8] = {0b00100,0b00100,0b00100,0b00100,0b00100,0b11111,0b01110,0b00100};

// [함수] 특정 줄만 깔끔하게 덮어쓰기 (깜박임 없이 잔상 제거)
void lcdPrintLine(int row, String text) {
  lcd.setCursor(0, row);
  lcd.print("                ");  // 16칸 공백으로 지우기
  lcd.setCursor(0, row);
  lcd.print(text);
}

// [setup]
Wire.begin();
lcd.init();
lcd.backlight();
lcd.createChar(0, UpArrow);    // 출력: lcd.write((byte)0);
lcd.createChar(1, DownArrow);  // 출력: lcd.write((byte)1);
lcdPrintLine(0, "Welcome I2C LCD");