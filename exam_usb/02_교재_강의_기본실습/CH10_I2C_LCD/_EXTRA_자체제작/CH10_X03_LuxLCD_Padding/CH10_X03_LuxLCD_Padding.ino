/*
 * ==================================================================
 * 코드명   : CH10_X03_LuxLCD_Padding
 * 분류     : [자체] 강의 [실습 3](CH10_04) 개선판 — LCD 잔상 제거
 * 구현 기능: BH1750 조도를 2초마다 읽어 LCD 2행에 "lux : 99.17" 를 16칸 공백 패딩하여 표시
 *            (1000.00 → 99.17 처럼 자릿수가 줄어도 뒤 글자 잔상이 남지 않음). 센서 응답 없으면 "sensor error".
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 자체 제작 (기반: original_code/CH10/CH10-04_BH1750LCD_lec.txt, wireSensorCtrl 은 CH10-07)
 * 준비 부품: NodeMCU 1, BH1750FVI 1, I2C 16x2 LCD 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : 센서·LCD 공통 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND, 센서 ADD-GND(0x23)
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력: LCD 1행 "Light Monitor" / 2행 "lux : 295.83    "
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주기, 라벨, 소수 자릿수
 * 원본 대비: (자체) ① 2행을 16칸까지 공백 패딩 ② while(Wire.available()<2) 무한대기 대신
 *            requestFrom 반환값(받은 바이트 수) 확인 → 센서 미연결 시 WDT 리셋 방지
 *            ③ 연속 모드 명령은 setup 에서 1회 + 180ms 대기 (첫 값부터 정상)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD 주소 (안 되면 0x3F)
byte lightSensorAddress = 0x23;      // 조도센서 주소(ADD=GND)
byte lightSensorCmd = 0x10;          // continuously H-resolution mode
const unsigned long INTERVAL = 2000; // 측정 주기
String label = "lux : ";             // 표시 라벨
int decimals = 2;                    // 소수 자릿수
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0;

// 문자열을 16칸이 될 때까지 공백으로 채움
String pad16(String s) {
  while (s.length() < 16) s += " ";
  return s;
}

// 조도 읽기: 성공하면 lux(0 이상), 실패하면 -1 반환
float readLux() {
  byte n = Wire.requestFrom(lightSensorAddress, (byte)2); // 2바이트 요청, 받은 수 리턴
  if (n < 2) return -1;            // 센서 응답 없음
  byte firstByte = Wire.read();    // 상위 바이트
  byte secondByte = Wire.read();   // 하위 바이트
  return (firstByte * 256 + secondByte) / 1.2;
}

// 시리얼·I2C·LCD 초기화, 센서 연속 측정 모드 시작
void setup() {
  Serial.begin(115200);
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.print("Light Monitor");

  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);  // 연속 고해상도 모드 시작
  Wire.endTransmission();
  delay(180);                  // 첫 측정 완료 대기(최대 180ms)
}

// 주기마다 조도를 읽어 패딩하여 표시
void loop() {
  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  float lux = readLux();
  String luxString;
  if (lux < 0) luxString = "sensor error";
  else luxString = label + String(lux, decimals);

  Serial.println(luxString);
  lcd.setCursor(0, 1);
  lcd.print(pad16(luxString)); // 뒤를 공백으로 채워 잔상 제거
}
