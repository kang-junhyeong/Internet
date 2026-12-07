const int ledPin = 14;  // D5 LED가 연결된 핀번호 변수 정의
int n = 0;
int maxn=0;
void setup() {
  //analogWriteRange(1023);  //또는 analogWriteResolution(10) 10비트 해상도
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  analogWriteResolution(n);
}
void loop() {
  // LED 밝기를 증가
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    Serial.print("입력된 내용: ");
    Serial.println(input);
    n = input.toInt();
    analogWriteResolution(n);
    maxn=pow(2, n)
  }
  for (int dutyCycle = 0; dutyCycle < maxn; dutyCycle++) {  // 듀티비를 증가
    analogWrite(ledPin, dutyCycle);                              // PWM으로 LED 밝기를 변경
    delay(1);                                                    // 1ms 대기
  }
  delay(1000);  // 1000ms 대기
  // LED 밝기를 감소
  for (int dutyCycle = maxn - 1; dutyCycle >= 0; dutyCycle--) {  // 듀티비 감소
    analogWrite(ledPin, dutyCycle);                                   // PWM으로 LED 밝기를 변경
    delay(1);                                                         // 1ms 대기
  }
  delay(1000);  // 1000ms 대기
}