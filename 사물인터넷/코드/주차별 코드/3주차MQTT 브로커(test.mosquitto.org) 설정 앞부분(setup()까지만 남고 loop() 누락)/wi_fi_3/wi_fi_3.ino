const int ledPin = 14; // D5 LED가 연결된 핀번호 변수 정의
void setup() {
analogWriteRange(1023); //또는 analogWriteResolution(10) 10비트 해상도
}
void loop() {
// LED 밝기를 증가
for(int dutyCycle = 0; dutyCycle < 1024; dutyCycle++){ // 듀티비를 증가
analogWrite(ledPin, dutyCycle); // PWM으로 LED 밝기를 변경
delay(1); // 1ms 대기
}
delay(1000); // 1000ms 대기
// LED 밝기를 감소
for(int dutyCycle = 1023; dutyCycle >= 0; dutyCycle--){ // 듀티비 감소
analogWrite(ledPin, dutyCycle); // PWM으로 LED 밝기를 변경
delay(1); // 1ms 대기
}
delay(1000); // 1000ms 대기
}