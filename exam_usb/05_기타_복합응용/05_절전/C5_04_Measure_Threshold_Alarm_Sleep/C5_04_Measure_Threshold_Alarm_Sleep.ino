/*
 * ==================================================================
 * 코드명   : C5_04_Measure_Threshold_Alarm_Sleep
 * 분류     : [자체] 15장 깊은 수면 + 6장 DHT22 + 4장 LED — 측정 → 임계값 검사 → 경보 깜빡임 → 다시 수면
 * 구현 기능: 깨어남 → DHT22 측정 →
 *              온도 >= TEMP_HIGH 또는 온도 <= TEMP_LOW 또는 습도 >= HUMI_HIGH → 경보:
 *                  LED(D5) + 온보드 LED 를 ALARM_BLINKS 번 빠르게 깜빡, "ALARM" 출력, ALARM_SLEEP_SEC(짧게) 수면
 *              정상 → LED 1번 짧게, "NORMAL" 출력, NORMAL_SLEEP_SEC 수면
 *            연속 경보 횟수·총 경보 횟수·측정 횟수를 RTC 메모리에 저장해 출력.
 *            측정 실패 시 "SENSOR ERROR" + LED 2번 길게 후 정상 주기로 수면.
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 자체 제작 (DHT·deepSleep: original_code/CH15/CH15-02_DeepSleepTimerWake_book.txt, RTC 메모리는 원문 외 API)
 * 준비 부품: NodeMCU 1, DHT22 1, LED 1 + 220Ω, 점퍼선
 * 라이브러리: DHT sensor library + Adafruit Unified Sensor
 * 핀 연결  : DHT22 DATA-D7(GPIO13), VCC-3V, GND / LED D5(GPIO14)-220Ω-GND / 온보드 LED D4
 *            업로드 "후에" D0(GPIO16) ↔ RST
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (DHT22 를 손으로 감싸 온도·습도를 올려 보면 경보 확인 가능)
 * 예상 출력: ===== 측정 #5 =====
 *            T=31.2C H=55.0%  (기준: T 18.0~30.0, H<80.0)
 *            ALARM : 온도 높음  (연속 2회, 총 3회) → LED 10번 깜빡
 *            10초 후 다시 측정 (경보 주기)
 *            / 정상이면  NORMAL → 30초 후 다시 측정
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 임계값, 수면 시간(정상/경보), 깜빡임 횟수, 핀
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 13;                       // D7 DHT22
#define DHTType DHT22
const int ledPin = 14;                       // D5 경보 LED (HIGH=켜짐)
const int boardLed = LED_BUILTIN;            // D4 온보드 LED (LOW=켜짐)
const float TEMP_HIGH = 30.0;                // 이 온도 이상 → 경보
const float TEMP_LOW = 18.0;                 // 이 온도 이하 → 경보
const float HUMI_HIGH = 80.0;                // 이 습도 이상 → 경보
const unsigned long NORMAL_SLEEP_SEC = 30;   // 정상일 때 수면 시간
const unsigned long ALARM_SLEEP_SEC = 10;    // 경보일 때 수면 시간(더 자주 확인)
const int ALARM_BLINKS = 10;                 // 경보 깜빡임 횟수
const unsigned long BLINK_MS = 100;          // 경보 깜빡임 간격
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// RTC 메모리: [0]MAGIC [1]측정 횟수 [2]연속 경보 [3]총 경보
const uint32_t RTC_MAGIC = 0xA1A2B0B0;
uint32_t rtcData[4];

// 두 LED 동시 깜빡임 n 번 (onMs 켜고 offMs 끔)
void blinkBoth(int n, unsigned long onMs, unsigned long offMs) {
  for (int i = 0; i < n; i++) {
    digitalWrite(ledPin, HIGH); digitalWrite(boardLed, LOW);
    delay(onMs);
    digitalWrite(ledPin, LOW);  digitalWrite(boardLed, HIGH);
    delay(offMs);
  }
}

// RTC 저장 후 깊은 수면
void saveAndSleep(unsigned long sec) {
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
  Serial.println(String(sec) + "초 후 다시 측정");
  delay(100);
  ESP.deepSleep(sec * 1000000UL);
}

// 1회 실행: 측정 → 판정 → 경보 → 수면
void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(boardLed, OUTPUT);
  digitalWrite(ledPin, LOW);
  digitalWrite(boardLed, HIGH);
  Serial.begin(115200);
  dht.begin();

  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (rtcData[0] != RTC_MAGIC || ESP.getResetReason() == "Power On") {
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0; rtcData[2] = 0; rtcData[3] = 0;
  }
  rtcData[1]++;

  delay(2000);                                   // DHT22 안정화
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  Serial.println();
  Serial.println("===== 측정 #" + String(rtcData[1]) + " =====");

  if (isnan(h) || isnan(t)) {
    Serial.println("SENSOR ERROR — DHT 센서 값을 읽는데 실패 !");
    blinkBoth(2, 500, 300);
    saveAndSleep(NORMAL_SLEEP_SEC);
  }

  Serial.println("T=" + String(t, 1) + "C H=" + String(h, 1) + "%  (기준: T " + String(TEMP_LOW, 1) + "~" +
                 String(TEMP_HIGH, 1) + ", H<" + String(HUMI_HIGH, 1) + ")");

  // ===== [시험 수정 구간: 판정] =====
  String cause = "";
  if (t >= TEMP_HIGH) cause += "온도 높음 ";
  if (t <= TEMP_LOW)  cause += "온도 낮음 ";
  if (h >= HUMI_HIGH) cause += "습도 높음 ";
  // ===== [판정 끝] =====

  if (cause.length() > 0) {                      // 경보
    rtcData[2]++; rtcData[3]++;
    Serial.println("ALARM : " + cause + " (연속 " + String(rtcData[2]) + "회, 총 " + String(rtcData[3]) + "회) → LED " +
                   String(ALARM_BLINKS) + "번 깜빡");
    blinkBoth(ALARM_BLINKS, BLINK_MS, BLINK_MS);
    saveAndSleep(ALARM_SLEEP_SEC);
  }
  else {                                         // 정상
    rtcData[2] = 0;                              // 연속 경보 초기화
    Serial.println("NORMAL (총 경보 " + String(rtcData[3]) + "회)");
    blinkBoth(1, 50, 0);
    saveAndSleep(NORMAL_SLEEP_SEC);
  }
}

// 반복: 사용 안 함
void loop() {
}
