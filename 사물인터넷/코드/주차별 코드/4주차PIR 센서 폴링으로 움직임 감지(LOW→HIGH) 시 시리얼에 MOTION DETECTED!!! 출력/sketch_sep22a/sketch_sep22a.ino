const int ledPin=D5; //D5 LED에 연결된 핀 번호 정의

const long timeInterval = 2000; // 깜박이는 시간 간격 (milliseconds)
unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
boolean ledState = HIGH; // 온보드 LED 끔

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, ledState); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, !ledState); // 초기상태로 오프보드 LED 끔
  Serial.begin(115200); // 통신속도 설정
}

void loop() {
  if (millis() - lastTime > timeInterval) { // 2초가 지났는지 확인
    lastTime = millis(); // 현재시간을 이전시간에 저장

    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState); // 온보드 LED 출력
    digitalWrite(ledPin, !ledState); // 오프보드 LED 출력

    if (ledState == LOW) {
      Serial.println("온보드 LED ON, 오프보드 LED ON");
    } else {
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
    }
  }
}