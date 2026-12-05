/*
 * ==================================================================
 * 코드명   : S12_P2_TouchTimerRGB
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET12 문제2 [과제 변형] (과제 10주 MQTT 모니터링 → 시리얼)
 * 구현 기능: 터치스위치 하강에지(터치)·상승에지(뗌) 모두 하드웨어 인터럽트(CHANGE)
 *            터치하는 동안 하드웨어 타이머(Timer1) 0.2초 인터럽트 5회 = 1초마다 RGB LED 순차 변경
 *            RED → GREEN → BLUE → 꺼짐 → RED ... (터치 순간 RED 바로 켜짐)
 *            터치가 없거나 떼면 바로 LED 꺼짐. 색이 바뀔 때마다 시리얼에 색 출력(과제의 MQTT Text Log 대체)
 *            떼었을 때 "터치 해제 → 꺼짐 (터치 3.4초, 색 변경 3회)" 출력
 * 장/주차  : 8장 하드웨어 인터럽트 + 9장 타이머 인터럽트 + 4장 RGB / 과제 10주 (task/10.png)
 * 출처     : survey/TASKS.md 10.png 전사(하강/상승 에지 인터럽트, 타이머 0.2초, 1초 간격, RED→GREEN→BLUE→꺼짐),
 *            교재 9장 Timer1 API(timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP), 5MHz)
 * 준비 부품: NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) + 220Ω 3
 * 라이브러리: 없음 (ESP8266 코어 timer1 API)
 * 핀 연결  : 터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW)
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), 공통-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (터치하고 3초 이상 유지 후 뗌)
 * 예상 출력:
 *   터치 시작 → RED
 *   1초 → GREEN
 *   2초 → BLUE
 *   3초 → 꺼짐
 *   터치 해제 → 꺼짐 (터치 3.4초, 색 변경 3회)
 * 인터넷   : 불필요 (원 과제의 MQTT Text Log → 시리얼 출력)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, TIMER_TICKS(0.2초), TICKS_PER_STEP(5회=1초), 색 순서
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define TOUCH_PIN D4         // GPIO2, 터치=LOW
#define RED_PIN   D1
#define GREEN_PIN D2
#define BLUE_PIN  D3
#define COMMON_ANODE false
#define TIMER_TICKS 1000000  // 0.2초 = 5,000,000 × 0.2 (DIV16 → 5MHz)
#define TICKS_PER_STEP 5     // 0.2초 × 5 = 1초마다 색 변경
#define NUM_COLORS 4
String colorName[NUM_COLORS] = {"RED", "GREEN", "BLUE", "꺼짐"};
int colorR[NUM_COLORS] = {1, 0, 0, 0};
int colorG[NUM_COLORS] = {0, 1, 0, 0};
int colorB[NUM_COLORS] = {0, 0, 1, 0};
// ===== [수정 구간 끝] =====

volatile boolean touching = false;    // 현재 터치 중인지 (ISR 에서 갱신)
volatile boolean edgeFlag = false;    // 에지 발생
volatile int tickCount = 0;           // 0.2초 인터럽트 횟수
volatile boolean stepFlag = false;    // 1초 지남 → 다음 색
int colorIndex = 0;
int stepCount = 0;                    // 이번 터치에서 색 바뀐 횟수
int elapsedSec = 0;                   // 이번 터치 경과 초
unsigned long touchStart = 0;
boolean ledActive = false;            // loop 기준 터치 처리 상태

// 터치 CHANGE ISR: 현재 레벨로 터치/뗌 판단 (플래그만)
void IRAM_ATTR touchISR() {
  touching = (digitalRead(TOUCH_PIN) == LOW);   // LOW = 터치
  edgeFlag = true;
}

// Timer1 ISR (0.2초): 터치 중이면 카운트, 5회마다 stepFlag
void IRAM_ATTR timerISR() {
  if (touching) {
    tickCount++;
    if (tickCount >= TICKS_PER_STEP) {
      tickCount = 0;
      stepFlag = true;
    }
  }
}

// RGB LED 켜기/끄기
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);
  RGBLED_Display(0, 0, 0);
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, CHANGE);   // 하강·상승 모두
  timer1_attachInterrupt(timerISR);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);   // 16분주(5MHz), 반복
  timer1_write(TIMER_TICKS);                       // 0.2초
  Serial.println();
  Serial.println("터치하는 동안 1초마다 RED → GREEN → BLUE → 꺼짐, 떼면 꺼짐");
}

void loop() {
  // 1) 에지 처리: 터치 시작 / 해제
  if (edgeFlag) {
    edgeFlag = false;
    if (touching && !ledActive) {             // 하강 에지: 터치 시작
      ledActive = true;
      noInterrupts();
      tickCount = 0;                           // 지금부터 1초 계산
      stepFlag = false;
      interrupts();
      colorIndex = 0;
      stepCount = 0;
      elapsedSec = 0;
      touchStart = millis();
      RGBLED_Display(colorR[0], colorG[0], colorB[0]);
      Serial.println("터치 시작 → " + colorName[0]);
    } else if (!touching && ledActive) {       // 상승 에지: 터치 해제
      ledActive = false;
      RGBLED_Display(0, 0, 0);
      Serial.println("터치 해제 → 꺼짐 (터치 " + String((millis() - touchStart) / 1000.0, 1) +
                     "초, 색 변경 " + String(stepCount) + "회)");
    }
  }

  // 2) 1초마다 다음 색
  if (stepFlag) {
    stepFlag = false;
    if (ledActive) {
      colorIndex = (colorIndex + 1) % NUM_COLORS;
      stepCount++;
      elapsedSec++;
      RGBLED_Display(colorR[colorIndex], colorG[colorIndex], colorB[colorIndex]);
      Serial.println(String(elapsedSec) + "초 → " + colorName[colorIndex]);
    }
  }
}
