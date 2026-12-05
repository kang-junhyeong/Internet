/*
 * ==================================================================
 * 코드명   : CH10_X02_DHT22_LCD
 * 분류     : [자체] 6장 DHT22 + 10장 I2C LCD 결합
 * 구현 기능: DHT22 온도·습도를 2초마다 읽어 LCD 1행 "Temp: 24.5°C", 2행 "Humi: 40.1 %" 표시 + 시리얼 출력.
 *            도(°) 기호는 ① 사용자 정의문자(createChar, 교재 방식) 또는 ② LCD 내장 문자 (char)223 중 선택.
 * 장/주차  : 10장 I2C (+6장 아날로그입력 DHT22) / 11주
 * 출처     : 자체 제작 (DHT 선언은 original_code/CH06/CH06-03_DHT22_book.txt, LCD 는 CH10-05 방식)
 * 준비 부품: NodeMCU 1, DHT22 1, I2C 16x2 LCD 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor, LiquidCrystal I2C
 * 핀 연결  : DHT22 1(VCC)-3V, 2(DATA)-D7(GPIO13), 3 NC, 4(GND)-GND
 *            LCD SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력: LCD "Temp: 24.5°C" / "Humi: 40.1 %" , 시리얼 "T=24.5C H=40.1%"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHT 핀, 주기, USE_CUSTOM_DEGREE
 * 원본 대비: (자체) 도 기호는 자료에 없음 — (char)223 은 HD44780 A00 롬 기준(대부분의 LCD), 미검증이면 createChar 사용.
 *            각 행은 16칸까지 공백으로 채워 이전 글자 잔상 제거. 읽기 실패(NaN) 시 "DHT read fail" 표시.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include "DHT.h"               // DHT 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin = 13;       // D7 DHT 센서에 연결된 핀 번호
#define DHTType DHT22        // DHT 타입 DHT22 (DHT11 이면 DHT11)
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD 주소 (안 되면 0x3F)
const unsigned long INTERVAL = 2000; // 측정 주기 (DHT22 는 2초 이상 권장)
const boolean USE_CUSTOM_DEGREE = true; // true: createChar 도 기호, false: (char)223 내장 문자
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
unsigned long lastTime = 0;

byte degreeChar[] = { // 5x8 도(°) 기호
  0b00110,
  0b01001,
  0b01001,
  0b00110,
  0b00000,
  0b00000,
  0b00000,
  0b00000};

// 문자열을 16칸이 될 때까지 공백으로 채움 (잔상 제거)
String pad16(String s) {
  while (s.length() < 16) s += " ";
  return s;
}

// 시리얼, DHT, LCD 초기화
void setup() {
  Serial.begin(115200);
  pinMode(DHTPin, INPUT);
  dht.begin(); // DHT 센서 초기화

  lcd.init();
  lcd.backlight();
  lcd.createChar(0, degreeChar); // 도 기호를 정의문자 ID 0 에 할당
  lcd.print("DHT22 + LCD");
}

// 주기마다 온습도를 읽어 LCD·시리얼 출력
void loop() {
  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  float h = dht.readHumidity();    // 습도(%)
  float t = dht.readTemperature(); // 섭씨 온도

  if (isnan(h) || isnan(t)) { // 읽기 실패 확인
    Serial.println("DHT 센서 읽기 실패 !");
    lcd.setCursor(0, 0); lcd.print(pad16("DHT read fail"));
    lcd.setCursor(0, 1); lcd.print(pad16("check D7 wire"));
    return;
  }

  Serial.println("T=" + String(t, 1) + "C H=" + String(h, 1) + "%");

  // 1행: Temp: 24.5°C
  lcd.setCursor(0, 0);
  String line1 = "Temp: " + String(t, 1);
  lcd.print(line1);
  if (USE_CUSTOM_DEGREE) lcd.write((byte)0); // 사용자 정의 도 기호
  else lcd.print((char)223);                 // LCD 내장 도 기호(0xDF)
  lcd.print("C");
  for (int i = line1.length() + 2; i < 16; i++) lcd.print(" "); // 나머지 칸 지우기

  // 2행: Humi: 40.1 %
  lcd.setCursor(0, 1);
  lcd.print(pad16("Humi: " + String(h, 1) + " %"));
}
