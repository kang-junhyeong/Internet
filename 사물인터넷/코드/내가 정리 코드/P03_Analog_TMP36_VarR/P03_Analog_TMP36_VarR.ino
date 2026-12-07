// [전역]
const int analogPin = A0;  // 0번 핀

// [함수] TMP36 섭씨 온도 읽기
float readTMP36() {
  int adc = analogRead(analogPin);
  float voltage = adc * 3.3 / 1023.0;
  return voltage * 100.0 - 50.0;
}

// [함수] 가변저항 mV 전압 읽기
int readVarR_mV() {
  int adc = analogRead(analogPin);
  return adc * 3300 / 1023;
}