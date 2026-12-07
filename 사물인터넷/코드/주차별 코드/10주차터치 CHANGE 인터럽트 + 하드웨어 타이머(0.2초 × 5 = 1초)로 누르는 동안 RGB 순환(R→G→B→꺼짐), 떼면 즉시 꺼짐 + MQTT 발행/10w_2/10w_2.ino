const int ledPin = 14;          // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2;  // D4 PIR 센서가 연결된 핀 번호 정의
// 하드웨어 ISR (움직임 감지)
ICACHE_RAM_ATTR void detectsMovement() {
  if (digitalRead(motionSensorPin) == HIGH) {  // RISING에서 인터럽트 발생
Serial.println("움직임 감지!!!");
digitalWrite(ledPin, HIGH);
  } else {  // FALLING에서 인터럽트 발생
    Serial.println("출력시간종료!!!");
    digitalWrite(ledPin, LOW);
  }
}
void setup() {
  pinMode(motionSensorPin, INPUT);  // PIR 센서를 입력으로 설정
  // 하드웨어 ISR (RISING 모드)
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, CHANGE);
  pinMode(ledPin, OUTPUT);    // LED 핀 출력 설정
  digitalWrite(ledPin, LOW);  // LED off
  Serial.begin(115200);       // 통신속도 설정
}
void loop() {
}