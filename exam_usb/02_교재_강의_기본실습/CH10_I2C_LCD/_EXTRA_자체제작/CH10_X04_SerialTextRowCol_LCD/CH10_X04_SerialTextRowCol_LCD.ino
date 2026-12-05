/*
 * ==================================================================
 * 코드명   : CH10_X04_SerialTextRowCol_LCD
 * 분류     : [자체] 과제 12주(1) "MQTT 통신을 활용한 I2C 문자 LCD 제어" 의 MQTT 없는(시리얼) 버전
 * 구현 기능: 시리얼 입력 "문자열 행(1~2) 열(1~16)" → LCD 해당 위치에 문자열 표시.
 *            문자열이 GetLight / GetTemp / GetHumi 이면 조도(BH1750) / 온도 / 습도(DHT22) 측정값을 그 위치에 표시.
 *            추가 명령: clear (LCD 전체 지우기)
 * 장/주차  : 10장 I2C (+6장 DHT22) / 과제 12주(1) (task/12.png)
 * 출처     : 자체 제작 — 과제 12.png 형식, 파싱은 교재 실험 10-6(CH10-06) 방식(indexOf/substring/toInt),
 *            조도 읽기는 CH10-07 wireSensorCtrl() 그대로
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD 1, BH1750FVI 1, DHT22 1
 * 라이브러리: Wire, LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : LCD·BH1750 공통 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V, GND-GND, BH1750 ADD-GND
 *            DHT22 DATA-D7(GPIO13), VCC-3V, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)  (No line ending 이어도 0.3초 타임아웃으로 처리됨)
 * 입력 예시: koreatech 1 2   /   GetLight 1 0   /   GetTemp 2 3   /   GetHumi 1 2   /   clear
 * 예상 출력: "koreatech 1 2" → LCD 1행 2열부터 koreatech  (setCursor(열-1, 행-1) = setCursor(1,0))
 *            "GetTemp 2 3"   → LCD 2행 3열부터 24.5C
 * 인터넷   : 불필요 (원래 과제는 MQTT Text Input → 시험장에서는 시리얼/LoRa 로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → CLEAR_BEFORE(표시 전 전체 지우기), SHOW_UNIT, 핀/주소
 *            [시험 수정 구간: 명령 처리] → 키워드 추가
 * 원본 대비: (자체) 과제 슬라이드 예 "GetLight 1 0" 은 열 0 → 형식(1~16)과 모순이므로 0 은 1열로 처리.
 *            문자열 안에 공백이 있어도 되도록 "마지막 두 공백" 기준으로 행·열을 분리(lastIndexOf).
 *            표시 전 지우기 여부는 슬라이드에 없음 → 기본은 지우지 않음(여러 값을 나란히 배치 가능).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include "DHT.h"               // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;                // D7 DHT22 DATA
#define DHTType DHT22
byte lightSensorAddress = 0x23;       // BH1750 주소(ADD=GND)
byte lightSensorCmd = 0x10;           // continuously H-resolution mode
const boolean CLEAR_BEFORE = false;   // true: 표시할 때마다 lcd.clear()
const boolean SHOW_UNIT = true;       // true: 값 뒤에 lx / C / % 붙임
String InitMessage = "Ready";         // 시작 메시지
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
byte readByte[2];         // 조도센서에서 읽은 2바이트

// 지정된 슬레이브로부터 바이트 수 만큼 데이터를 읽어오기 위한 함수 (CH10-07 원문)
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte) {
  Wire.beginTransmission(SensorAddress);
  Wire.write(SensorCmd);
  Wire.endTransmission();
  Wire.requestFrom(SensorAddress, numByte);
  int i = 0;
  while (Wire.available()) {
    *(dataByte + i) = Wire.read();
    i++;
  }
}

// 조도 문자열 반환
String getLightString() {
  readByte[0] = 0; readByte[1] = 0;
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte);
  float lux = (readByte[0] * 256 + readByte[1]) / 1.2;
  return String(lux, 1) + (SHOW_UNIT ? "lx" : "");
}

// 온도 문자열 반환 (실패 시 "Err")
String getTempString() {
  float t = dht.readTemperature();
  if (isnan(t)) return "Err";
  return String(t, 1) + (SHOW_UNIT ? "C" : "");
}

// 습도 문자열 반환 (실패 시 "Err")
String getHumiString() {
  float h = dht.readHumidity();
  if (isnan(h)) return "Err";
  return String(h, 1) + (SHOW_UNIT ? "%" : "");
}

// 초기화
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(300); // No line ending 일 때도 0.3초 후 문자열 처리
  Wire.begin();
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.print(InitMessage);
  Serial.println();
  Serial.println("형식: 문자열 행(1~2) 열(1~16)   예) koreatech 1 2 / GetLight 1 0 / GetTemp 2 3 / GetHumi 1 2 / clear");
}

// 시리얼 명령 수신 → 파싱 → LCD 표시
void loop() {
  if (!Serial.available()) return;

  String StringPayload = Serial.readStringUntil('\n'); // 한 줄 읽기
  StringPayload.trim();                                // '\r'·앞뒤 공백 제거
  if (StringPayload.length() == 0) return;
  Serial.println(" 수신 문자열 :" + StringPayload);

  if (StringPayload.equalsIgnoreCase("clear")) { // 전체 지우기 명령
    lcd.clear();
    Serial.println(" -> LCD clear");
    return;
  }

  // 마지막 공백 = 열 앞, 그 앞 공백 = 행 앞
  int sndBlank = StringPayload.lastIndexOf(' ');
  int fstBlank = (sndBlank > 0) ? StringPayload.lastIndexOf(' ', sndBlank - 1) : -1;
  if (fstBlank < 1) {
    Serial.println(" -> 형식 오류 (예: koreatech 1 2)");
    return;
  }
  String text = StringPayload.substring(0, fstBlank);                     // 문자열
  int row = StringPayload.substring(fstBlank + 1, sndBlank).toInt();      // 행(1~2)
  int col = StringPayload.substring(sndBlank + 1).toInt();                // 열(1~16)
  text.trim();

  if (row < 1 || row > 2) {
    Serial.println(" -> 행은 1~2");
    return;
  }
  if (col < 1) col = 1;   // "GetLight 1 0" 처럼 0 이 오면 1열로
  if (col > 16) {
    Serial.println(" -> 열은 1~16");
    return;
  }

  // ===== [시험 수정 구간: 명령 처리] =====
  String showText;
  if (text.equalsIgnoreCase("GetLight")) showText = getLightString();     // 조도
  else if (text.equalsIgnoreCase("GetTemp")) showText = getTempString();  // 온도
  else if (text.equalsIgnoreCase("GetHumi")) showText = getHumiString();  // 습도
  else showText = text;                                                   // 일반 문자열
  // ===== [명령 처리 끝] =====

  // 남은 칸 수만큼 자르기
  int room = 16 - (col - 1);
  if ((int)showText.length() > room) showText = showText.substring(0, room);

  if (CLEAR_BEFORE) lcd.clear();
  lcd.setCursor(col - 1, row - 1); // setCursor(열, 행) 은 0부터 → 1씩 뺌
  lcd.print(showText);

  Serial.println(" -> LCD " + String(row) + "행 " + String(col) + "열 : " + showText);
}
