/*
 * ==================================================================
 * 코드명   : CH12_01_SerialLED_readStringUntil
 * 분류     : [수업] 강의 [실습 1] / 교재 실험 12-1 기반 (원문 그대로, 수정 거의 없음)
 * 구현 기능: 시리얼 모니터에서 "LED ON"/"LED OFF" 입력 → 온보드 LED 켜기/끄기
 *            (폴링 방식, Serial.readStringUntil('\n') 사용)
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 강의 [12주] 시리얼통신_BT p.19~21, 교재 p.351~353 (실험 12-1)
 *            original_code/CH12/CH12-01_SerialLED_readStringUntil_lec.txt (_book.txt 는 주석만 다름)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = LED_BUILTIN = D4(GPIO2), 부논리(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LED ON  /  LED OFF
 * 예상 출력:  입력 명령 :LED ON   (LED 켜짐)
 *            입력 명령 :LED OFF  (LED 꺼짐)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 통신속도
 * 원본 대비: 원본 로직 그대로. 헤더/수정 구간 주석만 추가.
 *            (참고: "Both NL & CR" 이면 '\r' 이 남지만 indexOf 검사라 동작에는 지장 없음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const long SERIAL_BAUD = 115200; // 시리얼 모니터 통신속도
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로 부터 받은 문자열을 저장하는 변수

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

// 폴링: 수신 버퍼 확인 → '\n' 까지 읽어 분석
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    StringPayload = Serial.readStringUntil('\n'); // 수신버퍼에서 '\n' 까지 문자열을 읽어 '\n' 문자전 까지 문자열 변수에 저장
    Serial.println(" 입력 명령 :"+StringPayload);
    LEDCtrl(); // 수신문자열 분석
    StringPayload=""; // 문자열 초기화
  }
}
