// [전역]
volatile int timerTickCount = 0;
volatile int holdLedState = 0;
volatile bool stateChanged = false;
volatile bool isTouched = false;

// [ISR 1 - CHANGE 인터럽트 등록]
ICACHE_RAM_ATTR void onTouchChange() {
  if (digitalRead(touchPin) == LOW) {  // 터치 시작
    isTouched = true;
    timerTickCount = 0;
    holdLedState = 1;                  // 즉시 RED 시작
    stateChanged = true;
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
    timer1_write(1000000);             // 0.2초 (5MHz * 0.2s)
  } else {                             // 터치 뗌
    isTouched = false;
    timer1_disable();
    holdLedState = 0;                  // 즉시 꺼짐
    stateChanged = true;
  }
}

// [ISR 2 - Timer1 등록]
ICACHE_RAM_ATTR void onHoldTimerISR() {
  if (!isTouched) return;
  if (++timerTickCount >= 5) {         // 0.2초 * 5 = 1초
    timerTickCount = 0;
    holdLedState = (holdLedState % 4) + 1;  // 1->2->3->4->1
    stateChanged = true;
  }
}

// [loop]
if (stateChanged) {
  stateChanged = false;
  int disp = (holdLedState == 4) ? 0 : holdLedState;  // 4=꺼짐
  RGBLED_Display(disp);
}