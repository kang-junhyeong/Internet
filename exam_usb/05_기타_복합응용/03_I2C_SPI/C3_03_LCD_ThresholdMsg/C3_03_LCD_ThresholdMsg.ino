/*
 * ==================================================================
 * 코드명   : C3_03_LCD_ThresholdMsg
 * 분류     : [자체] DHT22 + BH1750 + I2C LCD + LED 결합 (임계값에 따른 메시지 변경)
 * 구현 기능: 2초마다 온도·습도·조도 측정 →
 *              1행 "T:24.5 H:40 HOT"  (온도 >= HOT_T → HOT, <= COLD_T → COLD, 그 외 OK)
 *              2행 "L:  35lx DARK"    (조도 < DARK_LUX → DARK, > BRIGHT_LUX → BRIGHT, 그 외 NORMAL)
 *            상태가 바뀔 때만 시리얼에 "[변화] TEMP OK→HOT" 출력, HOT/COLD/DARK 중 하나라도 있으면 LED(D5) ON.
 *            시리얼 명령으로 임계값 변경: HOT=28  COLD=18  DARK=50  BRIGHT=500  SHOW
 * 장/주차  : 6장 센서 + 10장 I2C + 4장 디지털출력 / 11주
 * 출처     : 자체 제작 (BH1750 raw Wire: original_code/CH10/CH10-04, DHT: CH15-02 교재판)
 * 준비 부품: NodeMCU 1, DHT22 1, BH1750 1, I2C 16x2 LCD 1, LED 1 + 220Ω (생략 가능)
 * 라이브러리: Wire, LiquidCrystal I2C, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : I2C 공유 SDA-D2(GPIO4), SCL-D1(GPIO5) (LCD 0x27, BH1750 0x23)
 *            DHT22 DATA-D7(GPIO13), VCC-3V, GND / LED D5(GPIO14)-220Ω-GND
 *            (BH1750 이 없으면 USE_BH1750=false → 2행에 습도 상태 표시)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: HOT=26   /   DARK=100   /   SHOW
 * 예상 출력: LCD "T:27.1 H:45 HOT " / "L:  35lx DARK   "
 *            시리얼 "[변화] TEMP OK -> HOT" / "HOT 임계값 = 26.0"
 *            SHOW → "HOT=26.0 COLD=18.0 DARK=50 BRIGHT=500"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 임계값, 메시지 문자열, 핀, BH1750 사용 여부
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>              // I2C 라이브러리
#include <LiquidCrystal_I2C.h> // LCD 라이브러리
#include "DHT.h"               // DHT 라이브러리

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;                // D7 DHT22 데이터
#define DHTType DHT22
const int ledPin = 14;                // D5 경보 LED
const bool USE_BH1750 = true;         // BH1750 미사용이면 false
byte lightSensorAddress = 0x23;       // BH1750 주소
float HOT_T = 28.0;                   // 이 온도 이상이면 HOT
float COLD_T = 18.0;                  // 이 온도 이하이면 COLD
float DARK_LUX = 50;                  // 이 조도 미만이면 DARK
float BRIGHT_LUX = 500;               // 이 조도 초과이면 BRIGHT
const unsigned long INTERVAL = 2000;  // 측정 주기(ms)
// 표시 메시지 (LCD 공간 때문에 6자 이하 권장)
const String MSG_HOT = "HOT", MSG_COLD = "COLD", MSG_TOK = "OK";
const String MSG_DARK = "DARK", MSG_BRIGHT = "BRIGHT", MSG_LNORM = "NORMAL";
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
unsigned long lastTime = 0;
String tempState = "";   // 직전 온도 상태 (변화 감지용)
String lightState = "";  // 직전 조도 상태

// 16칸 공백 채움
String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// 정수를 width 칸 오른쪽 정렬
String padLeft(String s, int width) {
  while ((int)s.length() < width) s = " " + s;
  return s;
}

// BH1750 조도 읽기 (실패 -1)
float readLux() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(0x10);                           // continuously H-resolution mode
  if (Wire.endTransmission() != 0) return -1;
  if (Wire.requestFrom(lightSensorAddress, (byte)2) < 2) return -1;
  byte firstByte = Wire.read();
  byte secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;
}

// 온도 → 상태 문자열
String getTempState(float t) {
  if (t >= HOT_T) return MSG_HOT;
  if (t <= COLD_T) return MSG_COLD;
  return MSG_TOK;
}

// 조도 → 상태 문자열
String getLightState(float lux) {
  if (lux < DARK_LUX) return MSG_DARK;
  if (lux > BRIGHT_LUX) return MSG_BRIGHT;
  return MSG_LNORM;
}

// 현재 임계값 출력
void showThresholds() {
  Serial.println("HOT=" + String(HOT_T, 1) + " COLD=" + String(COLD_T, 1) +
                 " DARK=" + String(DARK_LUX, 0) + " BRIGHT=" + String(BRIGHT_LUX, 0));
}

// ===== [시험 수정 구간: 명령 처리] =====
// 시리얼 명령 "이름=값" 처리
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd == "SHOW") { showThresholds(); return; }
  int eq = cmd.indexOf('=');
  if (eq < 0) { Serial.println("형식: HOT=28 / COLD=18 / DARK=50 / BRIGHT=500 / SHOW"); return; }
  String name = cmd.substring(0, eq);
  String valStr = cmd.substring(eq + 1);
  valStr.trim();
  if (valStr.length() == 0) { Serial.println("값이 없습니다"); return; }
  float v = valStr.toFloat();
  if (name == "HOT") HOT_T = v;
  else if (name == "COLD") COLD_T = v;
  else if (name == "DARK") DARK_LUX = v;
  else if (name == "BRIGHT") BRIGHT_LUX = v;
  else { Serial.println("알 수 없는 이름: " + name); return; }
  Serial.println(name + " 임계값 = " + String(v, 1));
  lastTime = millis() - INTERVAL;   // 바로 다시 측정해 반영
}
// ===== [명령 처리 끝] =====

// 1회 실행: 초기화
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  dht.begin();
  lcd.init();          // Wire.begin() 포함
  lcd.backlight();
  lcd.print("Threshold LCD");
  Serial.println();
  Serial.println("임계값 메시지 LCD 시작. 명령: HOT=28 COLD=18 DARK=50 BRIGHT=500 SHOW");
  showThresholds();
}

// 반복: 명령 수신 + 주기 측정/표시
void loop() {
  if (Serial.available()) {
    handleCommand(Serial.readStringUntil('\n'));
  }

  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  bool dhtOk = !(isnan(h) || isnan(t));

  // --- 1행: 온도/습도/상태 ---
  String newTemp = dhtOk ? getTempState(t) : "ERR";
  String line1;
  if (dhtOk) line1 = "T:" + String(t, 1) + " H:" + String((int)h) + " " + newTemp;
  else       line1 = "DHT22 ERROR";

  // --- 2행: 조도/상태 ---
  String newLight = "";
  String line2;
  if (USE_BH1750) {
    float lux = readLux();
    if (lux >= 0) {
      newLight = getLightState(lux);
      line2 = "L:" + padLeft(String((int)lux), 5) + "lx " + newLight;
    }
    else {
      newLight = "ERR";
      line2 = "BH1750 ERROR";
    }
  }
  else {
    line2 = dhtOk ? ("Humi " + String(h, 1) + "%") : "";
  }

  lcd.setCursor(0, 0); lcd.print(pad16(line1));
  lcd.setCursor(0, 1); lcd.print(pad16(line2));
  Serial.println(line1 + " | " + line2);

  // 상태가 바뀐 경우만 알림
  if (newTemp != tempState) {
    if (tempState != "") Serial.println("[변화] TEMP " + tempState + " -> " + newTemp);
    tempState = newTemp;
  }
  if (USE_BH1750 && newLight != lightState) {
    if (lightState != "") Serial.println("[변화] LIGHT " + lightState + " -> " + newLight);
    lightState = newLight;
  }

  // 경보 LED: HOT / COLD / DARK 중 하나라도 해당하면 ON
  bool alarm = (newTemp == MSG_HOT || newTemp == MSG_COLD || newLight == MSG_DARK);
  digitalWrite(ledPin, alarm ? HIGH : LOW);
}
