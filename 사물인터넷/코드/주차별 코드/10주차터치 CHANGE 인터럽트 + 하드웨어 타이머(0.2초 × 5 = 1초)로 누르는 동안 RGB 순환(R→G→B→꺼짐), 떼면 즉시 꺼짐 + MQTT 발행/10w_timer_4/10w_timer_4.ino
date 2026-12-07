const int ledPin = 14;
volatile int count = 0;
volatile bool stateChanged = false;

ICACHE_RAM_ATTR void onTimerISR() {
  count++;
  stateChanged = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  timer1_isr_init();
  timer1_attachInterrupt(onTimerISR);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
  timer1_write(5000000); // 정확히 1초 주기
}

void loop() {
  if (stateChanged) {
    stateChanged = false;
    Serial.print("Counter : ");
    Serial.println(count);

    if (count % 2 == 1) {
      digitalWrite(ledPin, HIGH); // 홀수 초: 켜짐
    } else {
      digitalWrite(ledPin, LOW);  // 짝수 초(2초): 꺼짐
    }
  }
}