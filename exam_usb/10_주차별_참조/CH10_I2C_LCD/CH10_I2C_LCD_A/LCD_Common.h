// [공통 코드] LCD 객체. setup에서 lcd.init(); lcd.backlight(); loop에서 lcd.setCursor(col,row); lcd.print(data). SDA D2/SCL D1, 0-based.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#ifndef LCD_ADDRESS
#define LCD_ADDRESS 0x27 // [수정] 실제 모듈 주소
#endif
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
