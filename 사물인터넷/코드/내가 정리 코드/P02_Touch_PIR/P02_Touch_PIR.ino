// [전역]
const int touchPin = 13;     // D7 추천 (기본 D4=2)
boolean lastTouch = HIGH;    // 터치 기본값 HIGH
boolean currTouch = HIGH;

const int pirPin = 2;        // D4
boolean lastPir = LOW;       // PIR 기본값 LOW
boolean currPir = LOW;

// [setup]
pinMode(touchPin, INPUT);
pinMode(pirPin, INPUT);

// [loop] - 터치센서 폴링 (누를 때=하강에지 / 뗄 때=상승에지)
currTouch = digitalRead(touchPin);
if (lastTouch == HIGH && currTouch == LOW) {
  // ★ 터치 눌림(하강 에지) 동작 ★
  delay(50);  // 채터링 방지
}
if (lastTouch == LOW && currTouch == HIGH) {
  // ★ 터치 뗌(상승 에지) 동작 ★
  delay(50);
}
lastTouch = currTouch;

// [loop] - PIR 센서 폴링
currPir = digitalRead(pirPin);
if (lastPir == LOW && currPir == HIGH) {
  Serial.println("MOTION DETECTED!!!");
}
if (lastPir == HIGH && currPir == LOW) {
  Serial.println("End Duration!!!");
}
lastPir = currPir;