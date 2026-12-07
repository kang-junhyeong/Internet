String StringPayload = "";   // 시리얼 모니터로부터 받은 문자열을 저장하는 변수
volatile boolean catchFrame = false;  // 문자열 수신 완료 결정 변수

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);     // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH);  // LED 끄기(부논리)
  Serial.begin(115200);             // 통신속도 설정
}

void LEDCtrl() {
  if (StringPayload.indexOf("LED ON") > -1) {          // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW);                    // LED 켜기
  } else if (StringPayload.indexOf("LED OFF") > -1) {  // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH);                   // LED 끄기
  }
}

void loop() {
  if (catchFrame) {  // 문자열이 정상적으로 수신되었는지 확인
    Serial.println(" 입력 명령 :" + StringPayload);
    LEDCtrl();           // 수신문자열 분석
    catchFrame = false;  // 전송 문자열 분석을 종료하고 초기화
  }
}

void serialEvent() {                             // 수신버퍼에 데이터가 있을 때마다 호출되는 콜백함수
  StringPayload = Serial.readStringUntil('\n');  // 수신버퍼에서 '\n' 까지 문자열을 읽어
                                                 // '\n' 문자전까지 문자열 변수에 저장
  catchFrame = true;                             // 수신 완료 설정
}