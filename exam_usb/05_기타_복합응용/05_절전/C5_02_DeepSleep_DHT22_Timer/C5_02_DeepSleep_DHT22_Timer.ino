/*
 * ==================================================================
 * 코드명   : C5_02_DeepSleep_DHT22_Timer
 * 분류     : [자체] 15장 실험 15-1 응용 — 타이머로 깨어나 DHT22 1회 측정 후 다시 깊은 수면
 * 구현 기능: 깨어남 → DHT22 측정(실패 시 2초 간격 최대 3회 재시도) → 측정 번호·온습도 출력 →
 *            RTC 메모리에 "이전 측정값, 최저/최고 온도, 측정 횟수"를 저장(깊은 수면 후에도 유지) →
 *            SLEEP_SEC 초 깊은 수면 → 반복.
 *            (교재 15-1 은 2초마다 5번 읽고 30초 수면 / 이 스케치는 "깨어날 때마다 1번" 측정하는 센서 노드형)
 * 장/주차  : 15장 수면모드 + 6장 DHT22 / 14주
 * 출처     : 자체 제작 (DHT·deepSleep: original_code/CH15/CH15-02_DeepSleepTimerWake_book.txt,
 *            RTC 메모리 API 는 원문에 없음 — 코어 3.1.2)
 * 준비 부품: NodeMCU 1, DHT22 1, 점퍼선 1
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 DATA-D7(GPIO13), VCC-3V, GND (교재 회로 그림 15.4)
 *            업로드 "후에" D0(GPIO16) ↔ RST 연결
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: ===== 측정 #4 (Deep-Sleep Wake) =====
 *            Temperature: 24.50 *C   Humidity: 40.10 %
 *            이전 측정   : 24.3 C / 40.5 %
 *            최저/최고   : 23.9 C / 24.6 C
 *            30초 동안 수면모드로 들어 갑니다.
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC, DHT 핀, 재시도 횟수
 * 원본 대비: 해당 없음(자체 제작)
 * 주의     : D0-RST 점퍼는 업로드 후 연결. 깨어난 직후 DHT22 는 안정화 시간이 필요해 첫 읽기 전에 2초 대기.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int DHTPin = 13;                 // D7 DHT22
#define DHTType DHT22
const unsigned long SLEEP_SEC = 30;    // 수면 시간(초) (교재 30초)
const int MAX_TRY = 3;                 // DHT 읽기 재시도 횟수
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// RTC 메모리 배치 (4바이트 단위): [0]MAGIC [1]측정횟수 [2]이전T×10 [3]이전H×10 [4]최저T×10 [5]최고T×10 [6]성공 측정 수
const uint32_t RTC_MAGIC = 0x0DEC2026;
uint32_t rtcData[7];

// 정수×10 값을 "24.5" 형식 문자열로
String x10ToStr(int32_t v) {
  return String(v / 10.0, 1);
}

// 깊은 수면 진입
void goSleep() {
  Serial.println(String(SLEEP_SEC) + "초 동안 수면모드로 들어 갑니다.");
  Serial.println();
  delay(100);
  ESP.deepSleep(SLEEP_SEC * 1000000UL);
}

// 1회 실행: 측정 → 저장 → 수면
void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  dht.begin();
  String reason = ESP.getResetReason();

  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  boolean firstRun = (rtcData[0] != RTC_MAGIC || reason == "Power On");
  if (firstRun) {
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0;
    rtcData[6] = 0;
  }

  delay(2000);                             // DHT22 안정화 대기
  float h = NAN, t = NAN;
  for (int i = 0; i < MAX_TRY; i++) {       // 실패하면 재시도
    h = dht.readHumidity();
    t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) break;
    Serial.println("DHT 센서 값을 읽는데 실패 ! (재시도 " + String(i + 1) + ")");
    delay(2000);
  }

  rtcData[1]++;                             // 측정 횟수
  Serial.println();
  Serial.println("===== 측정 #" + String(rtcData[1]) + " (" + reason + ") =====");

  if (isnan(h) || isnan(t)) {
    Serial.println("측정 실패 — 이번 회차는 저장하지 않음");
    ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
    goSleep();
  }

  Serial.println("Temperature: " + String(t) + " *C   Humidity: " + String(h) + " %");
  int32_t t10 = (int32_t)(t * 10);
  int32_t h10 = (int32_t)(h * 10);

  if (rtcData[6] == 0) {                    // 첫 성공 측정: 이전값 없음, 최저/최고 = 현재
    Serial.println("이전 측정   : (없음 — 첫 측정)");
    rtcData[4] = (uint32_t)t10;
    rtcData[5] = (uint32_t)t10;
  }
  else {
    Serial.println("이전 측정   : " + x10ToStr((int32_t)rtcData[2]) + " C / " + x10ToStr((int32_t)rtcData[3]) + " %");
    if (t10 < (int32_t)rtcData[4]) rtcData[4] = (uint32_t)t10;
    if (t10 > (int32_t)rtcData[5]) rtcData[5] = (uint32_t)t10;
  }
  Serial.println("최저/최고   : " + x10ToStr((int32_t)rtcData[4]) + " C / " + x10ToStr((int32_t)rtcData[5]) + " C");

  rtcData[2] = (uint32_t)t10;               // 이번 값을 "이전 값"으로 저장
  rtcData[3] = (uint32_t)h10;
  rtcData[6]++;                             // 성공 측정 수
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));

  goSleep();
}

// 반복: 사용 안 함
void loop() {
}
