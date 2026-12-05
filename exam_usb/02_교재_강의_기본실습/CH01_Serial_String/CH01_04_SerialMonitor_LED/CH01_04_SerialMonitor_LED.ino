/*
 * ==================================================================
 * 코드명   : CH01_04_SerialMonitor_LED
 * 분류     : [수업] 강의 1주 p.13~16 / 교재 그림 1.21~1.22 화면 단편 기반 (잘린 부분 보완)
 * 구현 기능: 시리얼 모니터에서 "LED ON" / "LED OFF" 입력 → 온보드 LED 켜기/끄기
 * 장/주차  : 1장 시리얼 / 1주 (완전판·외부 LED 포함판은 4장 실험 4-3 = CH04_03)
 * 출처     : 강의 [1주] p.13~14,16, 교재 p.28~29, original_code/CH01/CH01-04_SerialMonitor_LED_fragment_lec.txt
 *            보완 근거: original_code/CH04/CH04-03_SerialLEDCtrl_book.txt (같은 변수명·구조)
 * 준비 부품: NodeMCU 1 (외부 부품 없음)
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2), 부논리(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 또는 "Both NL & CR" 모두 가능 (indexOf 판정이라 '\r' 무관)
 * 입력 예시: LED ON   /   LED OFF
 * 예상 출력:  입력 명령 :LED ON  → 온보드 LED ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 명령 문자열
 * 원본 대비: 원문은 1~13행만 보임. 14행 이후(LED 끄기, LEDCtrl 닫기, loop)를
 *            교재 실험 4-3(CH04-03)과 같은 방식(read 누적 + '\n' 판정 + catchFrame)으로 보완.
 *            외부 LED(D5) 코드는 4-3에만 있으므로 여기서는 넣지 않음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const String CMD_ON  = "LED ON";   // 켜기 명령
const String CMD_OFF = "LED OFF";  // 끄기 명령
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로 부터 받은 문자열을 저장하는 변수
boolean catchFrame=false; // [보완] 문자열 수신 완료 여부 (CH04-03과 동일)

// 1회 실행: LED 출력 설정 후 끈 상태로 시작
void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // LED 끄기
  Serial.begin(115200); // 통신속도 설정
}

// 수신 문자열에 명령이 들어 있는지 검사해 LED 제어
void LEDCtrl() {
  if (StringPayload.indexOf(CMD_ON)>-1) { // 문자열 내에 LED ON이 있다면
    digitalWrite(LED_BUILTIN, LOW); // LED 켜기
    Serial.println("온보드 LED ON");
  }
  else if (StringPayload.indexOf(CMD_OFF)>-1) { // 문자열 내에 LED OFF가 있다면
    digitalWrite(LED_BUILTIN, HIGH); // [보완] LED 끄기 (원문 14행 판독불가)
    Serial.println("온보드 LED OFF");
  }
}

// 무한 반복: 한 글자씩 받아 '\n'이 오면 명령 처리 [보완: CH04-03 구조]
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
    Serial.println(" 입력 명령 :"+StringPayload);
    LEDCtrl(); // 수신문자열 분석
    catchFrame=false; // 초기화
    StringPayload=""; // 수신문자열 초기화
  }
}
