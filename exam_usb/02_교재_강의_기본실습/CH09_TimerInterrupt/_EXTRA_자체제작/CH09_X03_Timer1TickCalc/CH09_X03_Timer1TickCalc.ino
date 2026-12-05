/*
 * ==================================================================
 * 코드명   : CH09_X03_Timer1TickCalc
 * 분류     : [자체] 보충 — 하드웨어 Timer1 틱 계산(DIV1/DIV16/DIV256) 실습·검산용
 * 구현 기능: 시리얼로 주기(ms)를 입력하면 세 분주별 ticks 값을 계산해 표로 출력하고,
 *            가능한 분주(작은 분주 우선 = 더 정밀)로 Timer1을 시작. 직접 분주 지정도 가능.
 *            Timer1 ISR은 횟수+플래그만, loop에서 LED 반전 + 1초마다 실제 측정 주기 출력
 *            공식: ticks = 주기(ms) × 80,000 / 분주비   (최대 8,388,607틱)
 *              DIV1  : 80MHz,    1틱 0.0125us, 최대 약 104ms
 *              DIV16 : 5MHz,     1틱 0.2us,    최대 약 1677ms  (1초 = 5,000,000)
 *              DIV256: 312.5kHz, 1틱 3.2us,    최대 약 26843ms (1초 = 312,500)
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 자체 작성 (참고: 강의 [10주] timer1 함수 표, 교재 p.238 "16분주 → 5MHz, 5000000개 = 1초")
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1 (LED 없어도 시리얼로 확인 가능)
 * 라이브러리: 없음 (timer1_* 코어 내장)
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1000  (자동 분주)  /  D256 2000  /  D16 500  /  D1 50  /  STOP
 * 예상 출력: 주기 1000 ms → DIV1: 80000000 (범위 초과) | DIV16: 5000000 | DIV256: 312500
 *            → 선택: TIM_DIV16, timer1_write(5000000)
 *            틱 3회 | 측정 주기 ≈ 1000.0 ms
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀, 시작 주기
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14;                    // D5(GPIO14)
const unsigned long START_MS = 1000;      // 시작 주기(ms)
// ===== [수정 구간 끝] =====

const unsigned long MAX_TICKS = 8388607;  // timer1_write 최대값 (23비트)

volatile unsigned long tickCount = 0;     // Timer1 인터럽트 횟수
volatile boolean tickFlag = false;        // ISR → loop 플래그

boolean ledState = LOW;
unsigned long lastPrintTime = 0;
unsigned long lastPrintTicks = 0;
boolean running = false;

// Timer1 ISR: 횟수+플래그만 (IRAM_ATTR 필수)
void IRAM_ATTR timer1ISR() {
  tickCount++;
  tickFlag = true;
}

// 분주비(1/16/256)와 주기(ms)로 ticks 계산
double calcTicks(unsigned long ms, int divValue) {
  return (double)ms * 80000.0 / divValue;   // 80MHz/분주비 × 초 = 80000/분주비 × ms
}

// 분주비 → timer1_enable 상수(TIM_DIV1=0, TIM_DIV16=1, TIM_DIV256=3)
uint8_t divConst(int divValue) {
  if (divValue == 1) return TIM_DIV1;
  if (divValue == 16) return TIM_DIV16;
  return TIM_DIV256;
}

// 세 분주별 ticks 표 출력
void printTable(unsigned long ms) {
  int divs[3] = {1, 16, 256};
  Serial.print("주기 ");
  Serial.print(ms);
  Serial.print(" ms → ");
  for (int i = 0; i < 3; i++) {
    double t = calcTicks(ms, divs[i]);
    Serial.print("DIV");
    Serial.print(divs[i]);
    Serial.print(": ");
    Serial.print((unsigned long)(t + 0.5));
    if (t > MAX_TICKS) Serial.print(" (범위 초과)");
    if (i < 2) Serial.print(" | ");
  }
  Serial.println();
}

// 지정 분주(0이면 자동)로 Timer1 시작
void startTimer(unsigned long ms, int divValue) {
  if (ms == 0) { Serial.println("주기는 1 ms 이상"); return; }
  printTable(ms);

  if (divValue == 0) {                     // 자동: 범위 안에서 가장 작은 분주
    if (calcTicks(ms, 1) <= MAX_TICKS) divValue = 1;
    else if (calcTicks(ms, 16) <= MAX_TICKS) divValue = 16;
    else if (calcTicks(ms, 256) <= MAX_TICKS) divValue = 256;
    else { Serial.println("26843 ms 초과 → Timer1 불가 (ISR에서 횟수 세기로 해결)"); return; }
  }
  double t = calcTicks(ms, divValue);
  if (t > MAX_TICKS) { Serial.println("선택한 분주로는 범위 초과! 더 큰 분주 사용"); return; }
  unsigned long ticks = (unsigned long)(t + 0.5);

  timer1_disable();
  timer1_enable(divConst(divValue), TIM_EDGE, TIM_LOOP); // 분주, 에지, 반복
  timer1_write(ticks);                                   // 주기 설정 및 시작
  running = true;

  noInterrupts();
  tickCount = 0;
  interrupts();
  lastPrintTicks = 0;
  lastPrintTime = millis();

  Serial.print("→ 선택: TIM_DIV");
  Serial.print(divValue);
  Serial.print(", timer1_write(");
  Serial.print(ticks);
  Serial.println(")");
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  timer1_attachInterrupt(timer1ISR);       // Timer1 ISR 등록
  Serial.println("입력: 주기ms(자동) / D1 ms / D16 ms / D256 ms / STOP");
  startTimer(START_MS, 0);
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "STOP") {
      timer1_disable();                    // 타이머 해제
      running = false;
      Serial.println("Timer1 정지 (timer1_disable)");
    }
    else if (cmd.startsWith("D")) {        // 예: D256 2000
      int sp = cmd.indexOf(' ');
      if (sp < 0) { Serial.println("형식: D16 500"); }
      else {
        int divValue = cmd.substring(1, sp).toInt();
        unsigned long ms = cmd.substring(sp + 1).toInt();
        if (divValue == 1 || divValue == 16 || divValue == 256) startTimer(ms, divValue);
        else Serial.println("분주는 1, 16, 256 중 하나");
      }
    }
    else if (cmd.length() > 0) {
      long ms = cmd.toInt();
      if (ms > 0) startTimer(ms, 0);
      else Serial.println("숫자(ms)를 입력하세요");
    }
  }

  // 2) 틱마다 LED 반전
  if (tickFlag) {
    tickFlag = false;
    ledState = !ledState;
    digitalWrite(ledPin, ledState);
  }

  // 3) 1초마다 측정 주기 출력
  static unsigned long lastCheck = 0;
  if (running && millis() - lastCheck >= 1000) {
    lastCheck = millis();
    noInterrupts();
    unsigned long nowTicks = tickCount;
    interrupts();
    unsigned long dt = millis() - lastPrintTime;
    unsigned long dTicks = nowTicks - lastPrintTicks;
    Serial.print("틱 ");
    Serial.print(nowTicks);
    Serial.print("회 | 측정 주기 ≈ ");
    if (dTicks > 0) {
      Serial.print((double)dt / dTicks, 1);
      Serial.println(" ms");
    } else {
      Serial.println("(최근 1초 동안 틱 없음 — 주기가 1초보다 김)");
    }
    if (dTicks > 0) {             // 틱이 있었을 때만 기준점 갱신 (긴 주기 대비)
      lastPrintTime = millis();
      lastPrintTicks = nowTicks;
    }
  }
}
