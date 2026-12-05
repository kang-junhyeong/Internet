/*
 * ==================================================================
 * 코드명   : CH01_15_SerialRead_Accumulate
 * 분류     : [수업] 교재 실험 1-8 기반 (원문 그대로 컴파일됨)
 * 구현 기능: 시리얼 모니터 입력을 Serial.read()로 1바이트씩 String에 누적, '\n'을 받으면 문자열·길이 출력
 * 장/주차  : 1장 시리얼 / 1주
 * 출처     : 교재 p.39~40 (실험 1-8), original_code/CH01/CH01-15_SerialRead_Accumulate_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 반드시 "새 줄"(Newline)  ※ Both NL & CR 이면 '\r' 포함되어 길이 10
 * 입력 예시: Koreatech
 * 예상 출력:  수신 문자열 :Koreatech /  수신 문자열 길이 :9
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 종료 문자
 * 원본 대비: 굽은 따옴표 → 직선 따옴표. 종료 문자 '\n'을 상수로 뺐음(값 동일). 로직 변경 없음(trim 미사용 = 원문).
 *            '\r' 제거판은 _EXTRA_자체제작/CH01_X11_CRLF_Trim 참고.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char END_CHAR = '\n';   // 종료 문자 (새 줄)
// ===== [수정 구간 끝] =====

String StringPayload=""; // 시리얼 모니터로부터 받은 문자열을 저장하는 변수

// 1회 실행: 시리얼 시작
void setup() {
  Serial.begin(115200); // 통신속도 설정
}

// 무한 반복: 한 바이트씩 읽어 누적, 종료 문자면 출력 후 초기화
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch=Serial.read(); //버퍼에서 1바이트 읽음
    if(ch != END_CHAR) { //수신문자가 종료문자인지 확인
      StringPayload+=ch; //수신문자를 문자열에 추가
    }
    else {
      Serial.println(" 수신 문자열 :"+StringPayload); // 수신 문자열 출력
      Serial.println(" 수신 문자열 길이 :"+(String)StringPayload.length()); //수신문자열 길이 출력
      StringPayload=""; // 수신문자열 초기화
    }
  }
}
