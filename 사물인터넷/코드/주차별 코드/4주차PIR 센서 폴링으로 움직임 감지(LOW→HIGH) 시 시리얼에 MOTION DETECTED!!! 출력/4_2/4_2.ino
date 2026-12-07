// ESP8266_SerialMonitor_LEDCtrl[cite: 1]

const int ledPin=14; // D5(GPIO 14) LED에 연결된 핀 번호 정의[cite: 1]
String StringPayload=""; // 시리얼 모니터로부터 받은 문자열을 저장하는 변수[cite: 1]
boolean catchFrame=false; // 문자열 수신 완료 결정 변수, 초기값으로 false 설정[cite: 1]

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 핀 출력설정[cite: 1]
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정[cite: 1]
  digitalWrite(LED_BUILTIN, HIGH); // 초기상태로 온보드 LED 끔[cite: 1]
  digitalWrite(ledPin, LOW); // 초기상태로 오프보드 LED 끔[cite: 1]
  Serial.begin(115200); // 통신속도 설정[cite: 1]
}

void LEDCtrl() {
  if (StringPayload.indexOf("LED ON") > -1) { // 문자열 내에 LED ON이 있다면[cite: 1]
    digitalWrite(LED_BUILTIN, LOW); // 온보드 LED 켜기[cite: 1]
    digitalWrite(ledPin, HIGH); // 오프보드 LED 켜기[cite: 1]
    Serial.println("온보드 LED ON, 오프보드 LED ON");
  }
  else if (StringPayload.indexOf("LED OFF") > -1) { // 문자열 내에 LED OFF가 있다면[cite: 1]
    digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기[cite: 2]
    digitalWrite(ledPin, LOW); // 오프보드 LED 끄기[cite: 2]
    Serial.println("온보드 LED OFF, 오프보드 LED OFF");
  }
}

void loop() {
  if (Serial.available()) { // 수신 버퍼에 수신 데이터가 있는지 확인[cite: 2]
    char ch = Serial.read(); // 버퍼에서 1바이트 읽음[cite: 2]
    if (ch != '\n') { // 수신문자가 종료문자인지 확인[cite: 2]
      StringPayload += ch; // 수신문자를 문자열에 추가[cite: 2]
    }
    else {
      catchFrame = true; // 문자열이 정상적으로 수신 완료[cite: 2]
    }
  }

  if (catchFrame) { // 문자열이 정상적으로 수신되었는지 확인[cite: 2]
    Serial.println(" 입력 명령 :" + StringPayload);
    LEDCtrl(); // 수신문자열 분석[cite: 2]
    catchFrame = false; // 전송 문자열 분석을 종료하고 초기화[cite: 2]
    StringPayload = ""; // 수신문자열 초기화[cite: 2]
  }
}