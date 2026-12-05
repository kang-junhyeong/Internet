/*
 * ==================================================================
 * 코드명   : T05_X1_Serial_LCD
 * 분류     : [자체] 과제 5주(2) 응용 — 터치 횟수·색을 MQTT 대신 I2C 문자 LCD에 표시
 * 구현 기능: 시리얼 1 정방향 / 2 역방향 / reset. 터치 상승 에지마다 6색 순환.
 *            LCD 1행 "TOUCH: <횟수>  F|R"(F 정방향, R 역방향), 2행 "COLOR: <영문 색>" 표시 + 시리얼 출력.
 *            (문자 LCD는 한글 불가 → 영문 색 이름)
 * 장/주차  : 5장 디지털 입력 + 10장 I2C LCD / 과제 5주(2) 응용
 * 출처     : survey/TASKS.md 5.png, 02_교재_강의_기본실습/CH10_I2C_LCD (LCD 초기화 방식)
 * 준비 부품: NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + 220Ω 3, I2C LCD 16x2(0x27)
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : LCD SCL-D1(GPIO5), SDA-D2(GPIO4), VCC-5V(Vin), GND-GND
 *            RGB R-D5(GPIO14), G-D6(GPIO12), B-D7(GPIO13) 각 220Ω  ← D1/D2를 LCD가 쓰므로 재배치
 *            터치 S-D4(GPIO2)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 2 → (터치)
 * 예상 출력: LCD "TOUCH: 4       R" / "COLOR: GREEN"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소, RGB 핀, RISING_EDGE
 * 원본 대비: 자체 응용 (MQTT Progress/Text Log → LCD)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소 (안 되면 0x3F)
const int touchSensorPin = 2; // D4
const int rLedPin = 14; // D5
const int gLedPin = 12; // D6
const int bLedPin = 13; // D7
const boolean RISING_EDGE = true;
char choice = '1';
// ===== [수정 구간 끝] =====

boolean lastTouch = LOW;
boolean currentTouch = LOW;
int touchInputNum = 0;
int colorNum = 0;
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"};
String colorCode[] = {"OFF", "RED", "GREEN", "YELLOW", "BLUE", "WHITE"};

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 4 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

// LCD에 횟수·모드·색 표시
void lcdShow() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TOUCH: " + String(touchInputNum));
  lcd.setCursor(15, 0);
  lcd.print(choice == '1' ? "F" : "R");
  lcd.setCursor(0, 1);
  lcd.print("COLOR: " + colorCode[colorNum]);
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  lcd.init();      // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcdShow();
  lastTouch = digitalRead(touchSensorPin);
  Serial.println("\n1: 정방향  2: 역방향  reset");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in == "1" || in == "2") { choice = in.charAt(0); Serial.println(choice == '1' ? "정방향 모드" : "역방향 모드"); lcdShow(); }
    else if (in.equalsIgnoreCase("reset")) { touchInputNum = 0; colorNum = 0; RGBLED_Display(0); lcdShow(); Serial.println("초기화"); }
  }

  currentTouch = digitalRead(touchSensorPin);
  boolean edge = RISING_EDGE ? (lastTouch == LOW && currentTouch == HIGH)
                             : (lastTouch == HIGH && currentTouch == LOW);
  if (edge) {
    touchInputNum++;
    colorNum = (choice == '1') ? (colorNum + 1) % 6 : (colorNum + 5) % 6;
    RGBLED_Display(colorNum);
    lcdShow();
    Serial.println("터치 횟수: " + String(touchInputNum) + ", 색: " + color[colorNum]);
  }
  lastTouch = currentTouch;
}
