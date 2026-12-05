/*
 * ==================================================================
 * 코드명   : T15_03_IntEdge_BootReason
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 15주(1) 변형: 하드웨어 인터럽트 에지 + 부팅(깨어남) 원인 표시
 * 구현 기능: 동작은 T15_01 과 같음 (기본 빨강 / 1 = 하강 에지 / 2 = 상승 에지 색 변화 / 3 = 40초 깊은 수면 → 빨강)
 *            차이 ① 에지 검출을 attachInterrupt(FALLING / RISING)로 함: "1" → FALLING 으로, "2" → RISING 으로 다시 등록
 *            차이 ② 부팅 시 ESP.getResetReason() 과 rst_info 번호를 출력하고, 깊은 수면에서 깨어난 횟수를
 *                   RTC 메모리에 저장해 "타이머로 N번째 깨어남" 출력 (RTC 메모리는 깊은 수면 중에도 유지)
 *            시리얼 "r" → 현재 리셋 원인 다시 출력
 * 장/주차  : 15장 수면모드 + 8장 하드웨어 인터럽트 / 과제 15주(1) 변형
 * 출처     : survey/TASKS.md 15.png, original_code/CH08/CH08-06_TouchRGB_book.txt (attachInterrupt, IRAM_ATTR),
 *            original_code/CH15/CH15-02 (ESP.deepSleep). getResetReason/rst_info/RTC 메모리는 교재에 없는 기능(자체 보충).
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 터치스위치 1, 점퍼선(D0-RST)
 * 라이브러리: 없음 (user_interface.h 는 코어 내장)
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통 캐소드-GND / 터치 S-D5(GPIO14), V-3V3, R-GND
 *            ★ 업로드 후 D0(GPIO16) ↔ RST (D0 는 인터럽트 불가 → 터치는 D0 에 연결하면 안 됨)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1 → (터치) → 2 → (손 떼기) → 3 → (40초 대기) → r
 * 예상 출력:
 *   [부팅] 리셋 원인: External System (rst_info 6) → 전원/RST 버튼 → 깨어난 횟수 0 으로 시작
 *   시작: 빨간색
 *   > 1 → [모드] 1 = FALLING 인터럽트 등록    (터치) 하강 에지 → 색: 초록색
 *   > 3 → 40초 동안 깊은 절전모드 ...
 *   [부팅] 리셋 원인: Deep-Sleep Wake (rst_info 5) → 타이머로 1번째 깨어남
 *   시작: 빨간색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, SLEEP_US, DEBOUNCE_MS
 * 원본 대비: 해당 없음(자체 작성). ISR 은 IRAM_ATTR + volatile, 안에서 Serial 금지 → 플래그만 세우고 loop 에서 색 변경.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define RED_PIN   D1        // RGB 빨강 (GPIO5)
#define GREEN_PIN D2        // RGB 초록 (GPIO4)
#define BLUE_PIN  D3        // RGB 파랑 (GPIO0)
#define TOUCH_PIN D5        // 터치스위치 신호 (GPIO14, 인터럽트 가능 핀)
const bool COMMON_ANODE = false;            // 애노드 공통이면 true
const unsigned long SLEEP_US = 40000000UL;  // 40초 (µs)
const unsigned long DEBOUNCE_MS = 150;      // 중복 인터럽트 무시 시간
// ===== [수정 구간 끝] =====

extern "C" {
#include "user_interface.h"  // rst_info, REASON_DEEP_SLEEP_AWAKE 정의
}

const int COLOR_COUNT = 5;
String colorName[COLOR_COUNT] = {"빨간색", "초록색", "파란색", "백색", "끄기"};
int colorR[COLOR_COUNT] = {1, 0, 0, 1, 0};
int colorG[COLOR_COUNT] = {0, 1, 0, 1, 0};
int colorB[COLOR_COUNT] = {0, 0, 1, 1, 0};

int colorIndex = 0;                       // 현재 색
int edgeMode = 0;                         // 0 = 입력 전, 1 = FALLING, 2 = RISING
volatile boolean edgeFlag = false;        // ISR 에서 세우는 에지 발생 표시
volatile unsigned long lastEdgeTime = 0;  // 마지막 인정 에지 시각
const uint32_t RTC_MAGIC = 0x15A5EED0;    // RTC 메모리 값이 유효한지 표시
uint32_t wakeCount = 0;                   // 깊은 수면에서 깨어난 횟수

// 에지 ISR: 디바운스 후 플래그만 (Serial/delay 금지)
void IRAM_ATTR edgeOccur() {
  unsigned long now = millis();
  if (now - lastEdgeTime < DEBOUNCE_MS) return;
  lastEdgeTime = now;
  edgeFlag = true;
}

// RGB LED 켜기/끄기 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 현재 색 표시 + 이름 출력
void showColor() {
  RGBLED_Display(colorR[colorIndex], colorG[colorIndex], colorB[colorIndex]);
  Serial.println("색: " + colorName[colorIndex]);
}

// 리셋(부팅) 원인 출력
void printResetReason() {
  int reason = ESP.getResetInfoPtr()->reason;   // 0 전원, 5 깊은 수면 깨어남, 6 외부 리셋(RST) ...
  Serial.print("[부팅] 리셋 원인: " + ESP.getResetReason() + " (rst_info " + String(reason) + ")");
  if (reason == REASON_DEEP_SLEEP_AWAKE) Serial.println(" → 타이머로 " + String(wakeCount) + "번째 깨어남");
  else if (reason == REASON_DEFAULT_RST) Serial.println(" → 전원 인가");
  else if (reason == REASON_EXT_SYS_RST) Serial.println(" → RST 버튼/외부 리셋");
  else Serial.println();
}

// RTC 메모리로 깨어난 횟수 관리 (깊은 수면 깨어남이면 +1, 아니면 0)
void updateWakeCount() {
  uint32_t data[2] = {0, 0};
  ESP.rtcUserMemoryRead(0, data, sizeof(data));
  if (ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE && data[0] == RTC_MAGIC) wakeCount = data[1] + 1;
  else if (ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE) wakeCount = 1;
  else wakeCount = 0;
  data[0] = RTC_MAGIC;
  data[1] = wakeCount;
  ESP.rtcUserMemoryWrite(0, data, sizeof(data));
}

// 에지 종류에 맞춰 인터럽트 다시 등록
void setEdgeMode(int mode) {
  detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
  edgeMode = mode;
  edgeFlag = false;
  if (mode == 1) attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), edgeOccur, FALLING);
  else if (mode == 2) attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), edgeOccur, RISING);
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);
  colorIndex = 0;
  RGBLED_Display(1, 0, 0);            // 기본 빨간색
  delay(100);
  Serial.println();
  updateWakeCount();
  printResetReason();
  Serial.println("시작: 빨간색");
  Serial.println("1 = FALLING 색 변화, 2 = RISING 색 변화, 3 = 40초 깊은 절전, r = 리셋 원인");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: 명령 처리] =====
    if (cmd == "1") {
      setEdgeMode(1);
      Serial.println("[모드] 1 = FALLING(HIGH→LOW) 인터럽트 등록");
    } else if (cmd == "2") {
      setEdgeMode(2);
      Serial.println("[모드] 2 = RISING(LOW→HIGH) 인터럽트 등록");
    } else if (cmd == "3") {
      Serial.println("40초 동안 깊은 절전모드로 들어갑니다. (D0-RST 연결 확인)");
      detachInterrupt(digitalPinToInterrupt(TOUCH_PIN));
      RGBLED_Display(0, 0, 0);
      delay(300);
      ESP.deepSleep(SLEEP_US);
    } else if (cmd == "r" || cmd == "R") {
      printResetReason();
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (1/2/3/r)");
    }
    // ===== [명령 처리 끝] =====
  }

  // ISR 이 세운 플래그 처리 → 다음 색
  if (edgeFlag) {
    edgeFlag = false;
    colorIndex = (colorIndex + 1) % COLOR_COUNT;
    Serial.print(edgeMode == 1 ? "하강 에지 → " : "상승 에지 → ");
    showColor();
  }
}
