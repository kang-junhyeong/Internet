/*
 * ==================================================================
 * 코드명   : IT08_Timer1StopwatchLCD
 * 분류     : [자체] 복합 응용 (교재 실험 9-6 HW Timer1 스톱워치 + 8장 버튼 인터럽트 + 10장 LCD)
 * 구현 기능: 하드웨어 Timer1 (10ms 주기) 스톱워치
 *            START/STOP 버튼(인터럽트) : 시작 ↔ 정지
 *            RESET 버튼(인터럽트)      : 00:00.00 으로 초기화 (동작 중이면 0부터 계속)
 *            LCD 1행 "STOPWATCH   RUN/STOP", 2행 "mm:ss.cc" (100ms 마다 갱신)
 *            시리얼 S = 시작/정지, R = 리셋 (버튼 없이 시험할 때)
 * 장/주차  : 8·9·10장 / 복합
 * 출처     : 자체 제작 (참고: CH09_06_StopWatchHWTimer10ms — timer1_*, TIM_DIV16, 50000 = 10ms, 시간 계산식)
 * 준비 부품: NodeMCU 1, 푸시버튼 2, I2C LCD 16x2 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C  (timer1_* 는 코어 내장)
 * 핀 연결  : (버튼 한쪽은 핀, 다른 쪽은 GND — 내부 풀업 사용, 누르면 LOW)
 *   | 부품          | 부품 핀   | NodeMCU                     |
 *   |---------------|-----------|-----------------------------|
 *   | START/STOP 버튼 | 한쪽/반대 | D5 (GPIO14) / GND          |
 *   | RESET 버튼    | 한쪽/반대 | D6 (GPIO12) / GND           |
 *   | I2C LCD       | SDA / SCL | D2 (GPIO4) / D1 (GPIO5), VCC=VIN(5V) |
 *   ※ 터치센서(IM120710023)도 터치=LOW → PRESSED LOW 그대로 (검수 수정: 이전 주석 "누르면 HIGH"는 오류)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (START 버튼) … (START 버튼) … (RESET 버튼)   또는 시리얼 S / R
 * 예상 출력: 시리얼 "[START] 00:00.00" → "[STOP] 00:05.27" → "[RESET] 00:00.00"
 *            LCD "STOPWATCH    RUN" / "00:03.41"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 버튼 핀, PRESSED, TIMER_TICKS, DISPLAY_MS
 * 원본 대비: 해당 없음(자체 제작). Timer1 계산: 80MHz/16 = 5MHz, 50000 카운트 = 10ms
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD 주소 (안 되면 0x3F)
const int startStopPin = 14;  // D5 START/STOP 버튼
const int resetPin = 12;      // D6 RESET 버튼
#define PRESSED LOW           // 푸시버튼+내부풀업: LOW / 터치센서(IM120710023, 터치=LOW)도 LOW
#define TIMER_TICKS 50000     // 10ms (5MHz × 0.01s)
const unsigned long DISPLAY_MS = 100;  // 동작 중 LCD 갱신 주기(ms)
const unsigned long DEBOUNCE_MS = 200; // 버튼 채터링 무시(ms)
// ===== [수정 구간 끝] =====

volatile unsigned long countMS = 0;      // 10ms 마다 증가 (1 = 0.01초)
volatile boolean startStopFlag = false;  // START/STOP 버튼 눌림
volatile boolean resetFlag = false;      // RESET 버튼 눌림
volatile unsigned long lastStartISR = 0;
volatile unsigned long lastResetISR = 0;
boolean running = false;                 // 동작 중
unsigned long lastDisplay = 0;

// Timer1 ISR: 10ms 마다 카운트
void IRAM_ATTR timerISR() {
  countMS++;
}

// START/STOP 버튼 ISR
void IRAM_ATTR startStopISR() {
  unsigned long now = millis();
  if (now - lastStartISR > DEBOUNCE_MS) { lastStartISR = now; startStopFlag = true; }
}

// RESET 버튼 ISR
void IRAM_ATTR resetISR() {
  unsigned long now = millis();
  if (now - lastResetISR > DEBOUNCE_MS) { lastResetISR = now; resetFlag = true; }
}

// countMS → "mm:ss.cc" 문자열
String timeString(unsigned long c) {
  unsigned long hundredths = c % 100;    // 1/100초
  unsigned long secondsTmp = c / 100;
  unsigned long seconds = secondsTmp % 60;
  unsigned long minutes = secondsTmp / 60;
  char buf[12];
  sprintf(buf, "%02lu:%02lu.%02lu", minutes, seconds, hundredths);
  return String(buf);
}

// LCD 한 줄 출력 (공백으로 잔상 제거)
void lcdPrintLine(int row, String text) {
  while (text.length() < 16) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

// LCD 전체 표시
void showDisplay() {
  lcdPrintLine(0, running ? "STOPWATCH    RUN" : "STOPWATCH   STOP");
  lcdPrintLine(1, timeString(countMS));
}

// 시작/정지 전환
void toggleStartStop() {
  running = !running;
  if (running) {
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 16분주, 반복
    timer1_write(TIMER_TICKS);                    // 10ms
    Serial.println("[START] " + timeString(countMS));
  } else {
    timer1_disable();                             // 정지
    Serial.println("[STOP] " + timeString(countMS));
  }
  showDisplay();
}

// 리셋
void resetStopwatch() {
  noInterrupts();
  countMS = 0;
  interrupts();
  Serial.println("[RESET] " + timeString(0));
  showDisplay();
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();

  int inputMode = (PRESSED == LOW) ? INPUT_PULLUP : INPUT;
  int edge = (PRESSED == LOW) ? FALLING : RISING;
  pinMode(startStopPin, inputMode);
  pinMode(resetPin, inputMode);
  attachInterrupt(digitalPinToInterrupt(startStopPin), startStopISR, edge);
  attachInterrupt(digitalPinToInterrupt(resetPin), resetISR, edge);

  timer1_attachInterrupt(timerISR);  // Timer1 ISR 등록
  timer1_disable();                  // 처음엔 정지

  showDisplay();
  Serial.println();
  Serial.println("===== Timer1 스톱워치 (버튼 또는 시리얼 S/R) =====");
}

void loop() {
  // 1) 버튼 플래그 처리
  if (startStopFlag) { startStopFlag = false; toggleStartStop(); }
  if (resetFlag)     { resetFlag = false;     resetStopwatch(); }

  // 2) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "S") toggleStartStop();
    else if (rcvString == "R") resetStopwatch();
    else if (rcvString.length() > 0) Serial.println("명령: S(시작/정지), R(리셋)");
  }

  // 3) 동작 중이면 주기적으로 LCD 갱신
  if (running && millis() - lastDisplay >= DISPLAY_MS) {
    lastDisplay = millis();
    lcdPrintLine(1, timeString(countMS));
  }
}
