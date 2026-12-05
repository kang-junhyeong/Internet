/*
 * ==================================================================
 * 코드명   : CH04_03_SerialLEDCtrl
 * 분류     : [수업] 교재 실험 4-3 기반 (교재 전용, 강의에는 없음)
 * 구현 기능: 시리얼 모니터에서 "LED ON" / "LED OFF" 문자열을 받아 온보드·외부 LED 켜고 끄기 (폴링)
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 교재 p.118~120 (실험 4-3, ESP8266_SerialMonitor_LEDCtrl)
 *            original_code/CH04/CH04-03_SerialLEDCtrl_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 저항 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2, LOW=켜짐) / 외부 LED: D5(GPIO14) - 220Ω - LED - GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 필수 ('\n'이 와야 명령 처리)
 * 입력 예시: LED ON   /   LED OFF   (대소문자 구분)
 * 예상 출력:  입력 명령 :LED ON
 *            온보드 LED ON, 오프보드 LED ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀 / [시험 수정 구간: 명령 처리] → 명령 문자열
 * 원본 대비: 원문 로직 그대로. StringPayload.trim() 한 줄 추가("Both NL & CR"일 때 '\r' 제거, 판정 결과는 동일).
 *            indexOf는 부분 검색이라 "xxLED ONxx"도 ON으로 처리됨(원문 동작 유지).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin=14; //D5(GPIO 14) LED에 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로부터 받은 문자열을 저장하는 변수
boolean catchFrame=false; //문자열 수신 완료 결정 변수, 초기값으로 false 설정

// 핀 모드, 초기 LED 상태, 시리얼 초기화
void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 핀 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, LOW); // 초기상태로 오프보드 LED 끔
  Serial.begin(115200); // 통신속도 설정
}

// 수신 문자열을 분석해 LED 제어
void LEDCtrl() {
  // ===== [시험 수정 구간: 명령 처리] =====
  if (StringPayload.indexOf("LED ON")>-1) { // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW); // 온보드 LED 켜기
    digitalWrite(ledPin, HIGH);   // 오프보드 LED 켜기
    Serial.println("온보드 LED ON, 오프보드 LED ON");
  }
  else if (StringPayload.indexOf("LED OFF")>-1) { // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기
    digitalWrite(ledPin, LOW);   // 오프보드 LED 끄기
    Serial.println("온보드 LED OFF, 오프보드 LED OFF");
  }
  // ===== [수정 구간 끝] =====
}

// 1바이트씩 읽어 '\n'이 오면 한 줄(프레임) 완성 → LEDCtrl() 호출
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch=Serial.read(); //버퍼에서 1바이트 읽음
    if(ch != '\n') { //수신문자가 종료문자인지 확인
      StringPayload+=ch; //수신문자를 문자열에 추가
    }
    else {
      catchFrame=true; //문자열이 정상적으로 수신 완료
    }
  }

  if(catchFrame) { // 문자열이 정상적으로 수신되었는지 확인
    StringPayload.trim(); // [추가] 앞뒤 공백과 '\r' 제거
    Serial.println(" 입력 명령 :"+StringPayload);
    LEDCtrl(); // 수신문자열 분석
    catchFrame=false; // 전송 문자열 분석을 종료하고 초기화
    StringPayload=""; // 수신문자열 초기화
  }
}
