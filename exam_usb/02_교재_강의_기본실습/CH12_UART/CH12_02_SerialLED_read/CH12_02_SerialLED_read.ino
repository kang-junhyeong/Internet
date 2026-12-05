/*
 * ==================================================================
 * 코드명   : CH12_02_SerialLED_read
 * 분류     : [수업] 강의 [실습 2] / 교재 실험 12-2 기반 (교재 원문 오타 수정)
 * 구현 기능: 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기
 *            (폴링 방식, Serial.read() 로 1바이트씩 읽어 '\n' 이면 문자열 완성)
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 강의 p.22~23, 교재 p.354~355 (실험 12-2)
 *            original_code/CH12/CH12-02_SerialLED_read_book.txt, _lec.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = LED_BUILTIN = D4(GPIO2), 부논리(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)  ※ "No line ending" 이면 문자열이 끝나지 않음
 * 입력 예시: LED ON  /  LED OFF
 * 예상 출력:  입력 명령 :LED ON  /  입력 명령 :LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 통신속도
 * 원본 대비: 교재 오타 "booleancatchFrame=false;" → "boolean catchFrame=false;",
 *            "voidLEDCtrl() {" → "void LEDCtrl() {" (강의판과 동일하게). 그 외 로직 동일.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const long SERIAL_BAUD = 115200; // 시리얼 모니터 통신속도
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로 부터 받은 문자열을 저장하는 변수
boolean catchFrame=false; //문자열 수신 완료 결정 변수, 초기값으로 false 설정  (교재 오타 수정)

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // LED 끄기(부논리)
  Serial.begin(SERIAL_BAUD); // 통신속도 설정
}

// 수신 문자열에 "LED ON"/"LED OFF" 가 있는지 보고 LED 제어 (교재 오타 voidLEDCtrl 수정)
void LEDCtrl() {
  if (StringPayload.indexOf("LED ON")>-1) { // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW); // LED 켜기
  }
  else if (StringPayload.indexOf("LED OFF")>-1) { // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH); // LED 끄기
  }
}

// 1바이트씩 모으다가 '\n' 을 만나면 처리
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch=Serial.read(); //버퍼에서 1바이트 읽음
    if(ch != '\n') { //수신문자가 종료문자인지 확인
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
