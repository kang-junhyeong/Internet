/*
 * ==================================================================
 * 코드명   : T12_02_Serial_LCD_TextRowCol
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 12주(1) "MQTT 통신을 활용한 I2C 문자 LCD 제어" 의 시리얼판 (인터넷 불필요)
 * 구현 기능: 시리얼 입력 "문자열 행(1~2) 열(1~16)" → LCD 해당 위치에 문자열 표시 (MQTT Text Input 대신 시리얼 모니터)
 *            문자열이 GetLight / GetTemp / GetHumi 이면 조도(BH1750) / 온도 / 습도(DHT22) 측정값을 그 위치에 표시
 *            추가 명령: clear (LCD 전체 지우기)
 * 장/주차  : 10장 I2C (+6장 DHT22) / 과제 12주(1) (task/12.png)
 * 출처     : survey/TASKS.md 12.png, original_code/CH10/CH10-06_SerialToLCD_book.txt(indexOf/substring/toInt 파싱),
 *            CH10-07 wireSensorCtrl()(BH1750 raw Wire), original_code/CH06 DHT22
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD(0x27) 1, BH1750FVI 조도센서 1, DHT22 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : LCD·BH1750 공통 I2C: SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V3(LCD 는 흐리면 VIN 5V), GND-GND, BH1750 ADD-GND(0x23)
 *            DHT22 DATA-D7(GPIO13), VCC-3V3, GND-GND (모듈형 아니면 10KΩ 풀업)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 권장 (No line ending 이어도 0.3초 타임아웃으로 처리됨)
 * 입력 예시: koreatech 1 2   /   GetLight 1 0   /   GetTemp 2 3   /   GetHumi 1 2   /   clear   /   hello world 2 1
 * 예상 출력: " 수신 문자열 :koreatech 1 2" → " -> LCD 1행 2열 : koreatech"   (LCD 1행 2번째 칸부터 koreatech)
 *            "GetTemp 2 3" → " -> LCD 2행 3열 : 24.5°C"   "GetLight 1 0" → " -> LCD 1행 1열 : 312.5lx" (열 0 → 1열로 처리)
 *            "abc 3 1" → " -> 행은 1~2 (0 은 1행으로 처리)"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → CLEAR_BEFORE(표시 전 전체 지우기), SHOW_UNIT, ZERO_BASED(0부터 세는 형식으로 바꿀 때), 핀/주소
 *            [시험 수정 구간: 명령 처리] → 키워드 추가 (예: GetTime, GetCount)
 * 원본 대비: 해당 없음(자체 작성). 슬라이드 형식은 행 1~2, 열 1~16 (1부터) → setCursor(열-1, 행-1).
 *            예시 "GetLight 1 0" 은 열 0 → 형식과 모순 → 0 은 "첫 칸"(1열)으로 처리(행 0 도 1행). 거부하지 않음.
 *            문자열에 공백이 있어도 되도록 "마지막 두 공백" 기준으로 행·열 분리(lastIndexOf).
 *            표시 전 지우기 여부는 슬라이드에 없음 → 기본은 지우지 않음(여러 값을 나란히 배치 가능, clear 명령 제공).
 *            표시 문자열 뒤 SPACE_PAD 칸을 공백으로 덮어 이전 값의 남은 글자를 지움.
 * 검증 상태: (검수 수정: setup 에서 BH1750 측정 미리 시작 — 첫 GetLight 0 lx 방지) 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include "DHT.h"               // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define lcdAddress 0x27               // LCD 주소 (안 되면 0x3F)
#define lcdColumns 16                 // 열의 수
#define lcdRows 2                     // 행의 수
const int DHTPin = 13;                // D7 DHT22 DATA
#define DHTType DHT22                 // DHT 타입
byte lightSensorAddress = 0x23;       // BH1750 주소(ADD=GND)
byte lightSensorCmd = 0x10;           // continuously H-resolution mode
const boolean CLEAR_BEFORE = false;   // true: 표시할 때마다 lcd.clear()
const boolean SHOW_UNIT = true;       // true: 값 뒤에 lx / °C / % 붙임
const boolean ZERO_BASED = false;     // true: 행 0~1, 열 0~15 형식(교재 10-6 방식)으로 해석
const int SPACE_PAD = 2;              // 표시 뒤에 덮어쓸 공백 수 (이전 값 잔상 제거)
String InitMessage = "Ready";         // 시작 메시지
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성
DHT dht(DHTPin, DHTType); // DHT 객체 생성
byte readByte[2];         // 조도센서에서 읽은 2바이트

// 지정된 슬레이브로부터 바이트 수 만큼 데이터를 읽어오기 위한 함수 (CH10-07 원문)
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte) {
  Wire.beginTransmission(SensorAddress); //슬레이브 7비트 주소에 0(쓰기)을 붙인 값을 슬레이브에 전달
  Wire.write(SensorCmd);                 //커맨드를 버퍼에 쓰기
  Wire.endTransmission();                //버퍼에 저장된 바이트를 전송
  Wire.requestFrom(SensorAddress, numByte); //numByte 수 만큼의 데이터 요청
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
  float lux = (readByte[0] * 256 + readByte[1]) / 1.2;   // 조도 값 계산
  return String(lux, 1) + (SHOW_UNIT ? "lx" : "");
}

// 온도 문자열 반환 (실패 시 "Err")
String getTempString() {
  float t = dht.readTemperature();
  if (isnan(t)) return "Err";
  String s = String(t, 1);
  if (SHOW_UNIT) { s += (char)223; s += "C"; }   // (char)223 = LCD 의 '°'
  return s;
}

// 습도 문자열 반환 (실패 시 "Err")
String getHumiString() {
  float h = dht.readHumidity();
  if (isnan(h)) return "Err";
  return String(h, 1) + (SHOW_UNIT ? "%" : "");
}

// "문자열 행 열" 명령 하나 처리 → 결과 설명 문자열 반환 (MQTT/LoRa 판에서도 같은 함수 사용)
String processLcdCommand(String StringPayload) {
  StringPayload.trim();
  if (StringPayload.length() == 0) return "";
  if (StringPayload.equalsIgnoreCase("clear")) {   // 전체 지우기 명령
    lcd.clear();
    return "LCD clear";
  }

  // 마지막 공백 = 열 앞, 그 앞 공백 = 행 앞
  int sndBlank = StringPayload.lastIndexOf(' ');
  int fstBlank = (sndBlank > 0) ? StringPayload.lastIndexOf(' ', sndBlank - 1) : -1;
  if (fstBlank < 1) return "형식 오류 (예: koreatech 1 2)";
  String text = StringPayload.substring(0, fstBlank);                 // 문자열
  String rowStr = StringPayload.substring(fstBlank + 1, sndBlank);   // 행
  String colStr = StringPayload.substring(sndBlank + 1);             // 열
  text.trim();
  if (rowStr.length() == 0 || colStr.length() == 0 || !isDigit(rowStr.charAt(0)) || !isDigit(colStr.charAt(0)))
    return "행/열은 숫자 (예: koreatech 1 2)";
  int row = rowStr.toInt();
  int col = colStr.toInt();

  if (ZERO_BASED) { row = row + 1; col = col + 1; }   // 0부터 세는 형식이면 1부터로 바꿈
  if (row == 0) row = 1;                              // 0 은 첫 행으로
  if (col == 0) col = 1;                              // "GetLight 1 0" → 1열
  if (row > lcdRows) return "행은 1~" + String(lcdRows) + " (0 은 1행으로 처리)";
  if (col > lcdColumns) return "열은 1~" + String(lcdColumns) + " (0 은 1열로 처리)";

  // ===== [시험 수정 구간: 명령 처리] =====
  String showText;
  if (text.equalsIgnoreCase("GetLight")) showText = getLightString();     // 조도
  else if (text.equalsIgnoreCase("GetTemp")) showText = getTempString();  // 온도
  else if (text.equalsIgnoreCase("GetHumi")) showText = getHumiString();  // 습도
  else showText = text;                                                   // 일반 문자열
  // ===== [명령 처리 끝] =====

  int room = lcdColumns - (col - 1);                  // 그 줄에 남은 칸 수
  String padded = showText;
  for (int i = 0; i < SPACE_PAD; i++) padded += " ";  // 이전 값 잔상 지우기
  if ((int)padded.length() > room) padded = padded.substring(0, room);

  if (CLEAR_BEFORE) lcd.clear();
  lcd.setCursor(col - 1, row - 1);   // setCursor(열, 행) 은 0부터 → 1씩 뺌
  lcd.print(padded);
  return "LCD " + String(row) + "행 " + String(col) + "열 : " + showText;
}

// 초기화
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(300);  // No line ending 일 때도 0.3초 후 문자열 처리
  Wire.begin();            // I2C 시작 (LCD 와 BH1750 이 같은 버스)
  dht.begin();
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte); // 검수 수정: BH1750 연속 측정 미리 시작
  delay(180);              // 첫 측정(H-res 최대 180ms) 대기 → 첫 GetLight 가 0 lx 로 나오는 것 방지
  lcd.init();
  lcd.backlight();
  lcd.print(InitMessage);
  Serial.println();
  Serial.println("형식: 문자열 행(1~2) 열(1~16)   예) koreatech 1 2 / GetLight 1 0 / GetTemp 2 3 / GetHumi 1 2 / clear");
}

// 시리얼 명령 수신 → 처리
void loop() {
  if (!Serial.available()) return;
  String StringPayload = Serial.readStringUntil('\n'); // 한 줄 읽기
  StringPayload.trim();                                // '\r'·앞뒤 공백 제거
  if (StringPayload.length() == 0) return;
  Serial.println(" 수신 문자열 :" + StringPayload);
  Serial.println(" -> " + processLcdCommand(StringPayload));
}
