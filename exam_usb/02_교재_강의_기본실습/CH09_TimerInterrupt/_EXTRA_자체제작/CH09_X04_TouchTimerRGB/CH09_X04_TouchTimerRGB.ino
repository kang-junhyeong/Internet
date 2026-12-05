/*
 * ==================================================================
 * 코드명   : CH09_X04_TouchTimerRGB
 * 분류     : [자체] 응용 — 과제 10주(task/10.png) 로직을 MQTT 없이 구현 (HW 인터럽트 + 타이머 인터럽트 결합)
 * 구현 기능: 터치스위치 CHANGE 인터럽트 (터치=하강에지, 뗌=상승에지)
 *            - 하강에지(터치): 0.2초 타이머 인터럽트 시작 → 5번(1초)마다 RED→GREEN→BLUE→꺼짐→RED… 변경
 *            - 상승에지(뗌)  : 타이머 정지 + LED 바로 꺼짐
 *            ISR은 변수·플래그만 바꾸고, 시리얼 출력과 LED 표시는 loop에서 처리
 *            (MQTT 과제 원형으로 되돌릴 때는 "[MQTT 자리]" 주석 위치에 publishMessage 추가)
 * 장/주차  : 8장 하드웨어 인터럽트 + 9장 타이머 인터럽트 / 과제 10주
 * 출처     : 자체 작성 (참고: task/10.png 과제 10주, 교재 실험 8-4·9-3·9-5, CH08-05 CHANGE+digitalRead 구분)
 * 준비 부품: NodeMCU 1, 터치스위치(IM120710023) 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 3
 * 라이브러리: 없음 (USE_TICKER 1로 바꾸면 Ticker(코어 내장) 사용)
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V, G-GND (터치하면 LOW)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM(캐소드)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (터치를 3초 동안 유지했다가 뗌)
 * 예상 출력: [터치 시작] 0.2초 타이머 시작 → 색: RED
 *            색: GREEN  →  색: BLUE  →  [터치 해제] 타이머 정지 → 색: OFF
 * 인터넷   : 불필요 (원 과제는 MQTT 모니터링 — 시험장에서는 시리얼로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 터치 극성, 타이머 주기/횟수, 시작 즉시 RED 여부, 타이머 종류
 *            ※터치 시 HIGH가 되는 센서(5주 과제식)라면 TOUCH_ACTIVE를 HIGH로
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, USE_TICKER 0/1 모두) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define USE_TICKER 0                 // 0: 하드웨어 Timer1 (과제 문구 "하드웨어 타이머"), 1: Ticker
const int touchSensorPin = 2;        // D4(GPIO2) 터치스위치
const int rLedPin = 5;               // D1(GPIO5)
const int gLedPin = 4;               // D2(GPIO4)
const int bLedPin = 0;               // D3(GPIO0)
const int TOUCH_ACTIVE = LOW;        // 터치 중일 때 핀 값 (IM120710023: LOW)
const unsigned long TICK_MS = 200;   // 타이머 인터럽트 주기 0.2초
const int TICKS_PER_COLOR = 5;       // 0.2초 × 5 = 1초마다 색 변경
const boolean START_WITH_RED = true; // true: 터치 즉시 RED, false: 1초 뒤 RED
// ===== [수정 구간 끝] =====

#if USE_TICKER
#include <Ticker.h>
Ticker colorTimer;                   // Ticker 객체
#endif

// 색 번호: 0=OFF, 1=RED, 2=GREEN, 3=BLUE  (순서 RED→GREEN→BLUE→OFF→RED)
volatile int colorSelect = 0;        // 현재 색
volatile int tickCount = 0;          // 타이머 인터럽트 횟수
volatile boolean touching = false;   // 터치 중 여부
volatile boolean touchStartFlag = false; // 터치 시작 이벤트
volatile boolean touchEndFlag = false;   // 터치 해제 이벤트

int shownColor = -1;                 // loop에서 마지막으로 표시한 색

// 타이머 인터럽트: 0.2초마다 호출, 5번마다 다음 색
void IRAM_ATTR colorTimerISR() {
  if (!touching) return;
  tickCount++;
  if (tickCount >= TICKS_PER_COLOR) {
    tickCount = 0;
    colorSelect++;
    if (colorSelect == 4) colorSelect = 0;   // BLUE 다음 OFF, OFF 다음 RED
  }
}

// 타이머 시작 (0.2초 주기)
void IRAM_ATTR startColorTimer() {
#if USE_TICKER
  colorTimer.attach_ms(TICK_MS, colorTimerISR);
#else
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 16분주(5MHz), 반복
  timer1_write(TICK_MS * 5000);                 // 0.2초 = 1,000,000틱
#endif
}

// 타이머 정지
void IRAM_ATTR stopColorTimer() {
#if USE_TICKER
  colorTimer.detach();
#else
  timer1_disable();
#endif
}

// 하드웨어 인터럽트(CHANGE): 핀 값으로 하강/상승 에지 구분
void IRAM_ATTR touchISR() {
  if (digitalRead(touchSensorPin) == TOUCH_ACTIVE) {   // 터치함 (하강에지)
    if (touching) return;                              // 이미 터치 중이면 무시(떨림 대비)
    touching = true;
    tickCount = 0;
    colorSelect = START_WITH_RED ? 1 : 0;
    startColorTimer();
    touchStartFlag = true;
  } else {                                             // 뗌 (상승에지)
    if (!touching) return;
    touching = false;
    stopColorTimer();
    colorSelect = 0;                                   // 바로 꺼짐
    touchEndFlag = true;
  }
}

// 번호에 따라 RGB LED 색 출력 (0:끄기, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num) {
  digitalWrite(rLedPin, Num == 1 ? HIGH : LOW);
  digitalWrite(gLedPin, Num == 2 ? HIGH : LOW);
  digitalWrite(bLedPin, Num == 3 ? HIGH : LOW);
}

// 색 번호 → 이름
String colorName(int Num) {
  if (Num == 1) return "RED";
  if (Num == 2) return "GREEN";
  if (Num == 3) return "BLUE";
  return "OFF";
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  pinMode(touchSensorPin, INPUT_PULLUP);
#if !USE_TICKER
  timer1_attachInterrupt(colorTimerISR);   // Timer1 ISR 등록 (시작은 터치 때)
#endif
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchISR, CHANGE); // 하강+상승
  Serial.println("터치하고 있는 동안 1초마다 RED→GREEN→BLUE→OFF 순환, 떼면 꺼짐");
}

void loop() {
  if (touchStartFlag) {
    touchStartFlag = false;
    Serial.println("[터치 시작] 0.2초 타이머 시작");
  }
  if (touchEndFlag) {
    touchEndFlag = false;
    Serial.println("[터치 해제] 타이머 정지");
  }

  int c = colorSelect;                     // ISR 변수 복사 (int 하나는 한 번에 읽힘)
  if (c != shownColor) {                   // 색이 바뀌었을 때만 표시·출력
    shownColor = c;
    RGBLED_Display(c);
    Serial.println("색: " + colorName(c));
    // [MQTT 자리] publishMessage("color", colorName(c));  ← 원 과제: Text Log 판넬로 발행
  }
}
