/*
 * ==================================================================
 * 코드명   : C5_03_ExternalWake_ResetReason
 * 분류     : [자체] 15장 실험 15-2(터치 외부 깨우기) 응용 — 깨어난 원인 구분 + 원인별 횟수
 * 구현 기능: 깨어날 때마다 ESP.getResetReason()(문자열)과 리셋 원인 번호를 출력하고 "왜 깨어났는지" 판정:
 *              전원 인가(USB 연결) / 외부 깨우기(터치·RST 버튼) / 타이머 깨우기
 *            판정 결과별 횟수를 RTC 메모리에 누적 → DHT22 1회 측정·출력 → 온보드 LED (타이머 1번 / 외부 2번 / 전원 3번) →
 *            다시 깊은 수면.
 *              SLEEP_SEC = 0  : 교재 15-2 처럼 무기한 수면(ESP.deepSleep(0)) — 터치로만 깨어남
 *              SLEEP_SEC > 0  : 타이머 + 터치 둘 다로 깨어남 (D0-RST 도 연결)
 *            ★ ESP8266 한계: 깊은 수면 "중"에 RST 가 LOW 가 되어도 원인이 5(Deep-Sleep Wake)로 나오는 경우가 많음.
 *              → 무기한 수면(SLEEP_SEC=0) 후 원인 5 는 타이머일 수 없으므로 "외부 깨우기"로 판정(RTC 에 수면 종류 기록).
 *              → 타이머 수면 중 터치로 깨운 경우는 원인 5 로 같아 타이머와 구분 불가 → "타이머(또는 수면 중 터치)" 표시.
 *              → 깨어 있는 동안(측정 중) 터치하면 원인 6(External System) 으로 확실히 구분됨.
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 자체 제작 (터치→RST 배선, deepSleep(0): original_code/CH15/CH15-03_DeepSleepExternalWake_book.txt,
 *            getResetReason/RTC 메모리는 원문에 없음 — 코어 3.1.2 API)
 * 준비 부품: NodeMCU 1, 터치스위치(IM120710023) 1, DHT22 1, 점퍼선
 * 라이브러리: DHT sensor library + Adafruit Unified Sensor, (SDK 헤더 user_interface.h — 코어 내장)
 * 핀 연결  : 터치스위치 S(신호) → RST, V → 3V, R(GND) → GND   (터치 안 함 HIGH / 터치 LOW → 손 뗄 때 깨어남)
 *            DHT22 DATA-D7(GPIO13), VCC-3V, GND
 *            SLEEP_SEC > 0 일 때만: 업로드 후 D0(GPIO16) ↔ RST 추가 연결 (RST 에 터치 S 와 D0 를 함께 연결)
 * 시리얼   : 115200 bps
 * 입력 예시: (터치스위치를 눌렀다 뗌)  /  (USB 다시 꽂기)  /  (RST 버튼)
 * 예상 출력: ===== 부팅 =====
 *            getResetReason() : Deep-Sleep Wake   (번호 5)
 *            직전 수면 종류   : 무기한 수면
 *            판정             : 외부 깨우기 (터치/RST)
 *            누적: 전원 1 / 외부 3 / 타이머 0
 *            Humidity: 45.30 %  Temperature: 28.60 *C
 *            RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다.
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC(0=무기한), DHT 핀
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요 (특히 원인 번호 5/6 은 보드마다 확인)
 * ==================================================================
 */
extern "C" {
#include <user_interface.h>   // rst_info (리셋 원인 번호)
}
#include "DHT.h"

// ===== [시험 수정 구간] =====
const unsigned long SLEEP_SEC = 0;   // 0 = 무기한(터치로만) / 예: 30 = 30초 타이머 + 터치
const int DHTPin = 13;               // D7 DHT22
#define DHTType DHT22
const int LED_PIN = LED_BUILTIN;     // D4 온보드 LED (LOW=켜짐)
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);

// RTC 메모리: [0]MAGIC [1]직전 수면 종류(1=무기한, 2=타이머) [2]전원 횟수 [3]외부 횟수 [4]타이머 횟수
const uint32_t RTC_MAGIC = 0x7A0C4EAD;
uint32_t rtcData[5];

// 온보드 LED n 번 깜빡임
void blinkLED(int n) {
  for (int i = 0; i < n; i++) {
    digitalWrite(LED_PIN, LOW);  delay(200);
    digitalWrite(LED_PIN, HIGH); delay(200);
  }
}

// 1회 실행: 원인 판정 → 측정 → 수면
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  dht.begin();
  delay(100);

  String reasonStr = ESP.getResetReason();        // 문자열 원인
  int reason = ESP.getResetInfoPtr()->reason;     // 번호 원인: 0 전원, 5 깊은수면 깨어남, 6 외부 리셋 ...

  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (rtcData[0] != RTC_MAGIC || reason == REASON_DEFAULT_RST) { // 전원 인가 또는 첫 실행 → 초기화
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0; rtcData[2] = 0; rtcData[3] = 0; rtcData[4] = 0;
  }
  uint32_t lastSleep = rtcData[1];

  // --- 깨어난 원인 판정 ---
  String verdict;
  int blinks;
  if (reason == REASON_DEFAULT_RST) {              // 0: 전원 인가
    verdict = "전원 인가 (USB 연결)";
    rtcData[2]++; blinks = 3;
  }
  else if (reason == REASON_EXT_SYS_RST) {         // 6: 깨어 있을 때 RST LOW
    verdict = "외부 깨우기 (터치/RST, 깨어 있는 중)";
    rtcData[3]++; blinks = 2;
  }
  else if (reason == REASON_DEEP_SLEEP_AWAKE) {    // 5: 깊은 수면에서 깨어남
    if (lastSleep == 1) {                          // 무기한 수면은 타이머로 깰 수 없음 → 외부
      verdict = "외부 깨우기 (터치/RST)";
      rtcData[3]++; blinks = 2;
    }
    else {
      verdict = "타이머 깨우기 (또는 타이머 수면 중 터치 — 구분 불가)";
      rtcData[4]++; blinks = 1;
    }
  }
  else {
    verdict = "기타 리셋 (워치독/예외/재시작) 번호 " + String(reason);
    blinks = 5;
  }

  Serial.println();
  Serial.println("===== 부팅 =====");
  Serial.println("getResetReason() : " + reasonStr + "   (번호 " + String(reason) + ")");
  Serial.println("직전 수면 종류   : " + String(lastSleep == 1 ? "무기한 수면" : (lastSleep == 2 ? "타이머 수면" : "없음")));
  Serial.println("판정             : " + verdict);
  Serial.println("누적: 전원 " + String(rtcData[2]) + " / 외부 " + String(rtcData[3]) + " / 타이머 " + String(rtcData[4]));
  blinkLED(blinks);

  // --- DHT22 1회 측정 (교재 15-2 와 같은 출력) ---
  delay(1500);                                     // DHT22 안정화
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  Serial.println("--------------------");
  if (isnan(h) || isnan(t)) Serial.println("DHT 센서 값을 읽는데 실패 !");
  else Serial.println("Humidity: " + String(h) + " %  Temperature: " + String(t) + " *C");

  // --- 다음 수면 종류 기록 후 수면 ---
  rtcData[1] = (SLEEP_SEC == 0) ? 1 : 2;
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
  if (SLEEP_SEC == 0) {
    Serial.println("RST 핀이 LOW일 때까지 무기한 수면모드로 들어 갑니다.");
    delay(100);
    ESP.deepSleep(0);                              // 무기한 수면
  }
  else {
    Serial.println(String(SLEEP_SEC) + "초 타이머 수면 (터치로도 깨울 수 있음)");
    delay(100);
    ESP.deepSleep(SLEEP_SEC * 1000000UL);
  }
}

// 반복: 사용 안 함
void loop() {
}
