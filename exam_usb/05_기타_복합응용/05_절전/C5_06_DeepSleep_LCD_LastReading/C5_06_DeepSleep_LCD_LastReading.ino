/*
 * ==================================================================
 * 코드명   : C5_06_DeepSleep_LCD_LastReading
 * 분류     : [자체] 15장 깊은 수면 + 10장 I2C LCD + 6장 DHT22 — 수면 전에 마지막 측정값을 LCD 에 남김
 * 구현 기능: 깨어남 → LCD 초기화 직후 RTC 메모리의 "이전 측정값"을 먼저 표시("Prev 24.5C 40%") →
 *            DHT22 측정 → LCD 1행 "T:24.5C H:40.1%", 2행 "#5 Sleep 30s" 표시 + 시리얼 출력 →
 *            측정값을 RTC 메모리에 저장 → 깊은 수면.
 *            ESP8266 이 깊은 수면 중이어도 LCD 는 3V/VU 전원이 계속 들어가므로 마지막 글자가 화면에 그대로 남음.
 *            BACKLIGHT_OFF_IN_SLEEP = true 면 수면 직전 백라이트를 꺼서 전력 절약(글자는 남지만 어두워 잘 안 보임).
 * 장/주차  : 15장 수면모드 + 10장 I2C / 14주
 * 출처     : 자체 제작 (deepSleep·DHT: original_code/CH15/CH15-02 교재판, LCD: CH10-04, RTC 메모리는 원문 외 API)
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD 1, DHT22 1, 점퍼선
 * 라이브러리: Wire, LiquidCrystal I2C, DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : LCD SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-VU(5V), GND
 *            DHT22 DATA-D7(GPIO13), VCC-3V, GND
 *            업로드 "후에" D0(GPIO16) ↔ RST   (D0 는 수면 깨우기 전용이므로 다른 용도로 쓰지 말 것)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: (깨어난 직후) LCD "Prev 24.3C 41%  " / "Waking #5...    "
 *            (측정 후)     LCD "T:24.5C H:40.1% " / "#5 Sleep 30s    "   ← 수면 중에도 이 화면 유지
 *            시리얼 "#5  T=24.5C H=40.1%  → 30초 깊은 수면"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC, 표시 유지 시간, 백라이트 끄기 여부, LCD 주소
 * 원본 대비: 해당 없음(자체 제작)
 * 주의     : lcd.init() 은 화면을 지우므로 깨어날 때마다 잠깐 빈 화면이 보임 → 바로 이전 값을 다시 표시함.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);        // LCD 주소 (안 되면 0x3F)
const int DHTPin = 13;                     // D7 DHT22
#define DHTType DHT22
const unsigned long SLEEP_SEC = 30;        // 깊은 수면 시간(초)
const unsigned long SHOW_MS = 3000;        // 수면 전 결과 표시 시간(깨어 있는 시간)
const bool BACKLIGHT_OFF_IN_SLEEP = false; // true: 수면 직전 백라이트 끄기
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// RTC 메모리: [0]MAGIC [1]측정 횟수 [2]이전T×10 [3]이전H×10 [4]이전값 유효(1)
const uint32_t RTC_MAGIC = 0x1CD0DEE9;
uint32_t rtcData[5];

// 16칸 공백 채움
String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += " ";
  return s;
}

// LCD 두 줄 출력
void showLCD(String line1, String line2) {
  lcd.setCursor(0, 0); lcd.print(pad16(line1));
  lcd.setCursor(0, 1); lcd.print(pad16(line2));
}

// 1회 실행: 이전값 표시 → 측정 → 표시 → 저장 → 수면
void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.init();
  lcd.backlight();

  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (rtcData[0] != RTC_MAGIC || ESP.getResetReason() == "Power On") {
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0; rtcData[2] = 0; rtcData[3] = 0; rtcData[4] = 0;
  }
  rtcData[1]++;

  // 1) 이전 측정값 먼저 표시
  if (rtcData[4] == 1) {
    String prev = "Prev " + String((int32_t)rtcData[2] / 10.0, 1) + "C " + String((int32_t)rtcData[3] / 10) + "%";
    showLCD(prev, "Waking #" + String(rtcData[1]) + "...");
  }
  else {
    showLCD("No prev data", "Waking #" + String(rtcData[1]) + "...");
  }

  // 2) 측정
  delay(2000);                                   // DHT22 안정화
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  String sleepMsg = "#" + String(rtcData[1]) + " Sleep " + String(SLEEP_SEC) + "s";
  Serial.println();
  if (isnan(h) || isnan(t)) {
    Serial.println("#" + String(rtcData[1]) + "  DHT 센서 값을 읽는데 실패 !");
    showLCD("DHT22 ERROR", sleepMsg);            // 이전 값은 RTC 에 그대로 유지
  }
  else {
    // 3) 결과 표시 + 저장
    showLCD("T:" + String(t, 1) + "C H:" + String(h, 1) + "%", sleepMsg);
    Serial.println("#" + String(rtcData[1]) + "  T=" + String(t, 1) + "C H=" + String(h, 1) + "%  → " + String(SLEEP_SEC) + "초 깊은 수면");
    rtcData[2] = (uint32_t)(int32_t)(t * 10);
    rtcData[3] = (uint32_t)(int32_t)(h * 10);
    rtcData[4] = 1;
  }
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));

  // 4) 잠시 표시 후 수면 (LCD 내용은 수면 중에도 남음)
  delay(SHOW_MS);
  if (BACKLIGHT_OFF_IN_SLEEP) lcd.noBacklight();
  delay(50);
  ESP.deepSleep(SLEEP_SEC * 1000000UL);
}

// 반복: 사용 안 함
void loop() {
}
