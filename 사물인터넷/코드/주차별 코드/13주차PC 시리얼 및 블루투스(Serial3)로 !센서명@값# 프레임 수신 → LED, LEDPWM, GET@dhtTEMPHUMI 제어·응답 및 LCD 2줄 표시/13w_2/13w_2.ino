String StringPayload=""; // 시리얼 모니터로부터 받은 문자열을 저장하는 변수
boolean catchFrame=false; //문자열 수신 완료 결정 변수, 초기값으로 false 설정

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // LED 끄기(부논리)
  Serial.begin(115200); // 통신속도 설정
}

void LEDCtrl() {
  if (StringPayload.indexOf("LED ON")>-1) { // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW); // LED 켜기
  }
  else if (StringPayload.indexOf("LED OFF")>-1) { // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH); // LED 끄기
  }
}

void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch=Serial.read(); //버퍼에서 1바이트 읽음
    if(ch!= '\n') { //수신문자가 종료문자인지 확인
      StringPayload+=ch; //수신문자를 문자열에 추가
    }
    else {
      catchFrame=true; //문자열이 정상적으로 수신
    }
  }
  
  if(catchFrame) { // 문자열이 정상적으로 수신되었는지 확인
    Serial.println(" 입력 명령 :"+StringPayload);
    LEDCtrl(); // 수신문자열 분석
    catchFrame=false; // 전송 문자열 분석을 종료하고 초기화
    StringPayload=""; // 수신문자열 초기화
  }
}