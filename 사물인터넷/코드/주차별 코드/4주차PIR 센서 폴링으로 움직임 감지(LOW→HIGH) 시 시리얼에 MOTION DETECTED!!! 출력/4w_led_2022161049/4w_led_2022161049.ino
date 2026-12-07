const int motionSensorPin = 2;   // D4 PIR 센서가 연결된 핀 번호 정의
boolean lastPirStatus = LOW;     //이전 PIR 상태
boolean currentPirStatus = LOW;  //현재 PIR 상태
void setup() {
  pinMode(motionSensorPin, INPUT);  // PIR 센서를 입력으로 설정
  Serial.begin(115200);             // 통신속도 설정
}
void loop() {
  currentPirStatus = digitalRead(motionSensorPin);         //현재 PIR 센서 상태 읽음
  if (lastPirStatus == LOW && currentPirStatus == HIGH) {  //움직임 감지 (LOW to HIGH)
    Serial.println("MOTION DETECTED!!!");
  }
  lastPirStatus = currentPirStatus;  //이전 PIR 상태를 현재 PIR 상태로 변경
}