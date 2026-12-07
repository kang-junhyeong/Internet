const int motionSensorPin = 2;  // D4 PIR 센서가 연결된 핀 번호 정의
// 하드웨어 ISR (움직임 감지)
ICACHE_RAM_ATTR void detectsMovement() {
Serial.println("움직임 감지!!!");
}
void setup() {
  pinMode(motionSensorPin, INPUT);  // PIR 센서를 입력으로 설정
  // 하드웨어 ISR (RISING 모드)
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);
  Serial.begin(115200);  // 통신속도 설정
}
void loop() {
}