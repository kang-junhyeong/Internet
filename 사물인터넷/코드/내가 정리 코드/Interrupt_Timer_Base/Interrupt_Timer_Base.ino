#include <Ticker.h>

const int intrPin = 13;  // ★ D0(16) 제외! 추천: D7(13) 또는 D4(2) ★
volatile boolean intrFlag = false;
volatile boolean timerFlag = false;
volatile int tickCount = 0;

Ticker myTicker;

// 1. 외부 하드웨어 인터럽트 ISR
ICACHE_RAM_ATTR void onPinISR() {
  intrFlag = true;
}

// 2. 하드웨어 타이머(Timer1) ISR
// TIM_DIV16(5MHz) 기준: 1초 = 5000000, 0.2초 = 1000000, 0.5초 = 2500000
// (최대 틱값 8388607 ≈ 1.67초 → 2초 이상은 tickCount로 누적)
ICACHE_RAM_ATTR void onTimer1ISR() {
  tickCount++;
  timerFlag = true;
}

// 3. Ticker ISR (초 또는 ms 단위 필요 시 사용)
void onTickerISR() {
  timerFlag = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(intrPin, INPUT);

  // 모드: RISING(LOW->HIGH), FALLING(HIGH->LOW), CHANGE(둘 다)
  attachInterrupt(digitalPinToInterrupt(intrPin), onPinISR, CHANGE);

  // [선택 A] 하드웨어 타이머1 시작 (예: 1초 주기)
  timer1_isr_init();
  timer1_attachInterrupt(onTimer1ISR);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  timer1_write(5000000);  // 1초 (0.2초면 1000000)

  // [선택 B] Ticker 사용 시 위 Timer1 4줄 주석 처리 후 아래 사용
  // myTicker.attach(1, onTickerISR);      // 1초마다
  // myTicker.attach_ms(500, onTickerISR); // 500ms마다
}

void loop() {
  if (intrFlag) {
    intrFlag = false;
    int state = digitalRead(intrPin);
    Serial.println("인터럽트 발생! 현재 핀 상태: " + String(state));
  }

  if (timerFlag) {
    timerFlag = false;
    Serial.println("타이머 틱: " + String(tickCount));
    // 멈출 때: timer1_disable(); 또는 myTicker.detach();
  }
}