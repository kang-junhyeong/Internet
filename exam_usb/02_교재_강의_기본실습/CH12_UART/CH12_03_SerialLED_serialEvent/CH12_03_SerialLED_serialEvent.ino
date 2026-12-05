/*
 * ==================================================================
 * 코드명   : CH12_03_SerialLED_serialEvent
 * 분류     : [수업] 강의 [실습 3] / 교재 실험 12-3 기반 (교재 volatile String 수정)
 * 구현 기능: 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기
 *            (시리얼 인터럽트 방식 = serialEvent() 콜백 + readStringUntil)
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 강의 p.24~25, 교재 p.355~356 (실험 12-3)
 *            original_code/CH12/CH12-03_SerialLED_serialEvent_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = LED_BUILTIN = D4(GPIO2), 부논리(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LED ON  /  LED OFF
 * 예상 출력:  입력 명령 :LED ON  /  입력 명령 :LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 통신속도
 * 원본 대비: 교재판 "volatile String StringPayload" → "String StringPayload" (강의판과 동일).
 *            volatile String 에 indexOf()/대입을 하면 "discards qualifiers" 컴파일 오류가 남.
 *            serialEvent()는 ESP8266 에서 실제 하드웨어 인터럽트가 아니라 loop() 가 한 번 끝날
 *            때마다 수신 데이터가 있으면 호출되므로 String 을 써도 안전함.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const long SERIAL_BAUD = 115200; // 시리얼 모니터 통신속도
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로 부터 받은 문자열을 저장하는 변수 (교재: volatile String → 컴파일 오류라 제거)
volatile boolean catchFrame=false; //문자열 수신 완료 결정 변수, 초기값으로 false 설정

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // LED 끄기(부논리)
  Serial.begin(SERIAL_BAUD); // 통신속도 설정
}

// 수신 문자열에 "LED ON"/"LED OFF" 가 있는지 보고 LED 제어
void LEDCtrl() {
  if (StringPayload.indexOf("LED ON")>-1) { // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW); // LED 켜기
  }
  else if (StringPayload.indexOf("LED OFF")>-1) { // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH); // LED 끄기
  }
}

// 수신 완료 표시(catchFrame)가 되면 처리
void loop() {
  if(catchFrame) { // 문자열이 정상적으로 수신되었는지 확인
    Serial.println(" 입력 명령 :"+StringPayload);
    LEDCtrl();
    catchFrame=false; // 전송 문자열 분석을 종료하고 초기화
  }
}

// 수신버퍼에 데이터가 있을 때 마다 호출되는 콜백함수
void serialEvent(){
    StringPayload=Serial.readStringUntil('\n'); // 수신버퍼에서 '\n' 까지 문자열을 읽어 '\n' 문자전 까지 문자열 변수에 저장
    catchFrame=true; // 수신 완료 설정
}
