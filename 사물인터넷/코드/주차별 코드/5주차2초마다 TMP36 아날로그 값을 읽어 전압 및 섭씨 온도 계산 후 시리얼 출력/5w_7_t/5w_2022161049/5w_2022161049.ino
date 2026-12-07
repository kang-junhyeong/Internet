const int tmp36TempPin = 0;  // 온도센서와 연결된 핀번호 변수 정의
void setup() {
  Serial.begin(115200);  //통신속도 설정
}
void loop() {
  int getTempC = analogRead(tmp36TempPin);                   //아날로그 입력핀에서AD값 읽음
  float voltage = getTempC * 3.3 / 1023.0;                   // V 단위로 전압값 환산
  float tempC = voltage * 100 - 50;                          // 온도로 환산
  Serial.println(" Temperature : " + String(tempC) + " C");  //온도 출력
  delay(2000);
}