/*
 * ==================================================================
 * 코드명   : S09_P2_Timer1Stopwatch
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET09 문제2 [예상] (교재 9장 Timer1 스톱워치 확장)
 * 구현 기능: 하드웨어 Timer1 10ms 인터럽트로 시간 카운트 (countMS: 10ms 단위)
 *            터치스위치(D4) 터치(FALLING 인터럽트)마다 시작 ↔ 정지 토글
 *            실행 중 1초마다 "경과 00:05" 출력, 정지 시 "정지 mm:ss.cc"
 *            시리얼 "LAP" → "LAP n : mm:ss.cc" (실행 중에만), "RESET" → 0으로 초기화(정지 상태에서만)
 * 장/주차  : 8장 하드웨어 인터럽트 + 9장 타이머 인터럽트(Timer1) / 9~10주
 * 출처     : 교재 실험 9-x 스톱워치(timer1_attachInterrupt, timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP),
 *            timer1_write(50000)=10ms) — 02_교재_강의_기본실습/CH09_TimerInterrupt/CH09_06_StopWatchHWTimer10ms
 * 준비 부품: NodeMCU 1, 터치스위치 1
 * 라이브러리: 없음 (ESP8266 코어 timer1 API)
 * 핀 연결  : 터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (터치) / LAP / (터치) / RESET
 * 예상 출력:
 *   스톱워치 준비. 터치 = 시작/정지, LAP, RESET
 *   ▶ 시작
 *   경과 00:01  경과 00:02 ...
 *   > LAP → LAP 1 : 00:02.47
 *   ■ 정지 00:04.12
 *   > RESET → 00:00.00 초기화
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 터치 핀, TIMER_TICKS(10ms), 디바운스
 * 원본 대비: 교재는 시리얼 입력 분(minute)까지 측정 → 여기서는 터치 시작/정지 + LAP/RESET 로 변경.
 *            Timer1 설정값·ISR 구조(countMS++, timerFlag)는 교재와 동일.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define TOUCH_PIN   D4       // 터치스위치 S (GPIO2), 터치=LOW
#define TIMER_TICKS 50000    // 10ms (DIV16 → 5MHz, 50000 카운트)
const unsigned long DEBOUNCE_MS = 250;
// ===== [수정 구간 끝] =====

volatile unsigned long countMS = 0;       // 10ms마다 1 증가
volatile boolean timerFlag = false;       // 10ms 지남
volatile boolean touchFlag = false;       // 터치 발생
volatile unsigned long lastTouchTime = 0;
boolean running = false;                  // 실행 중인지
int lapNo = 0;                            // 랩 번호
unsigned long lastPrintSec = 0;           // 마지막으로 출력한 초

// Timer1 ISR: 10ms마다 카운트 + 플래그 (교재 구조)
void IRAM_ATTR timerISR() {
  countMS++;
  timerFlag = true;
}

// 터치 ISR: 디바운스 후 플래그
void IRAM_ATTR touchISR() {
  unsigned long now = millis();
  if (now - lastTouchTime > DEBOUNCE_MS) {
    lastTouchTime = now;
    touchFlag = true;
  }
}

// 10ms 카운트 → "mm:ss.cc" 문자열
String timeString(unsigned long cms) {
  unsigned long cs = cms % 100;           // 1/100초
  unsigned long totalSec = cms / 100;
  unsigned long sec = totalSec % 60;
  unsigned long minute = totalSec / 60;
  char buf[12];
  sprintf(buf, "%02lu:%02lu.%02lu", minute, sec, cs);
  return String(buf);
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  timer1_attachInterrupt(timerISR);                // 타이머 ISR 등록
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);   // 16분주, 반복
  timer1_write(TIMER_TICKS);                       // 10ms
  timer1_disable();                                // 처음엔 정지
  attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchISR, FALLING);
  Serial.println();
  Serial.println("스톱워치 준비. 터치 = 시작/정지, 시리얼 LAP / RESET");
}

void loop() {
  // 1) 터치 → 시작/정지 토글
  if (touchFlag) {
    touchFlag = false;
    if (!running) {
      running = true;
      timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
      timer1_write(TIMER_TICKS);
      Serial.println("▶ 시작 (" + timeString(countMS) + "부터)");
    } else {
      running = false;
      timer1_disable();
      Serial.println("■ 정지 " + timeString(countMS));
    }
  }

  // 2) 실행 중 1초마다 경과 출력
  if (timerFlag) {
    timerFlag = false;
    unsigned long sec = countMS / 100;
    if (running && sec != lastPrintSec) {
      lastPrintSec = sec;
      Serial.println("경과 " + timeString(countMS).substring(0, 5));
    }
  }

  // 3) 시리얼 LAP / RESET
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "LAP") {
      if (running) {
        lapNo++;
        Serial.println("> LAP → LAP " + String(lapNo) + " : " + timeString(countMS));
      } else {
        Serial.println("> LAP → 실행 중이 아님");
      }
    } else if (cmd == "RESET") {
      if (running) {
        Serial.println("> RESET → 정지 후 초기화하세요");
      } else {
        noInterrupts();
        countMS = 0;
        interrupts();
        lapNo = 0;
        lastPrintSec = 0;
        Serial.println("> RESET → " + timeString(0) + " 초기화");
      }
    } else if (cmd.length() > 0) {
      Serial.println("명령: LAP / RESET (시작·정지는 터치)");
    }
  }
}
