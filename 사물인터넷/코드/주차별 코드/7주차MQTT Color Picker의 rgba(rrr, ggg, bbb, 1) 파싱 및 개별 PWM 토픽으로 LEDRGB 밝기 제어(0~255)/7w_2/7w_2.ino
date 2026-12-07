const int varRPin = 0;  // 가변저항과 연결된 핀번호 변수 정의
const int ledPin = 14;  // D5 LED가 연결된 핀번호 변수 정의
int getVarR = 0;        // ADC 값
void setup() {
  analogWriteRange(1023);  //또는 analogWriteResolution(10) 10비트 해상도
  Serial.begin(115200);    //통신속도 설정
}
void loop() {
  getVarR = analogRead(varRPin);  //아날로그 입력핀에서 AD값 읽음
  analogWrite(ledPin, getVarR);   // PWM으로 LED 밝기를 변경
  Serial.println("AD값, PWM 파형듀티비 값 = " + (String)getVarR);
}