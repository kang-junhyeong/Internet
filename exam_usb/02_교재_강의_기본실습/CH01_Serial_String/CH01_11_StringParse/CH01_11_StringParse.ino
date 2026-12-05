/*
 * ==================================================================
 * 코드명   : CH01_11_StringParse
 * 분류     : [수업] 교재 실험 1-4 기반 (원문 그대로 컴파일됨)
 * 구현 기능: 프레임 "@TMP#25!" 에서 '@','#','!' 위치를 indexOf로 찾고 substring으로 "TMP", "25" 분리
 * 장/주차  : 1장 아두이노 문법(String 파싱) / 1주
 * 출처     : 교재 p.35 (실험 1-4), original_code/CH01/CH01-11_StringParse_indexOf_substring_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (문자열 고정) → 시리얼 입력판은 _EXTRA_자체제작/CH01_X07_Frame_AtHashBang
 * 예상 출력: @TMP#25! / @ index : 0 / # index : 4 / ! index : 7 / TMP / 25
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → rcvMsg, 구분 문자
 * 원본 대비: 굽은 따옴표 → 직선 따옴표. 구분 문자를 상수로 뺐음(값 동일). 로직 변경 없음.
 *            substring(시작, 끝): 시작 포함, 끝 미포함 → 그래서 startChP+1 부터 middleChP 앞까지.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH  = '@';   // 시작 문자
const char MIDDLE_CH = '#';   // 구분 문자
const char END_CH    = '!';   // 종료 문자
// ===== [수정 구간 끝] =====

// 1회 실행: 고정 문자열을 파싱해 결과 출력
void setup() {
  Serial.begin(115200); //시리얼 통신개방, 통신속도 설정

  Serial.println();
  String rcvMsg="@TMP#25!";   // [시험 수정 구간] 파싱할 문자열
  Serial.println(rcvMsg); // 문자열 출력

  int startChP=rcvMsg.indexOf(START_CH); // 문자 '@'의 위치
  int middleChP=rcvMsg.indexOf(MIDDLE_CH); // 문자 '#'의 위치
  int endChP=rcvMsg.indexOf(END_CH); // 문자 '!'의 위치

  Serial.println("@ index : "+(String) startChP); // 문자 '@'의 위치 출력
  Serial.println("# index : "+(String) middleChP); // 문자 '#'의 위치 출력
  Serial.println("! index : "+(String) endChP); // 문자 '!'의 위치 출력
  Serial.println(rcvMsg.substring(startChP+1,middleChP)); // 부분 문자열 출력 → TMP
  Serial.println(rcvMsg.substring(middleChP+1,endChP)); // 부분 문자열 출력 → 25
}

// 무한 반복: 할 일 없음
void loop() {

}
