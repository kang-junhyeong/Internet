/*
 * ==================================================================
 * 코드명   : CH01_16_SerialReadStringUntil
 * 분류     : [수업] 교재 실험 1-9 기반 (원문 그대로 컴파일됨)
 * 구현 기능: Serial.readStringUntil('\n')으로 한 줄을 통째로 받아 문자열·길이 출력 (실험 1-8 간결판)
 * 장/주차  : 1장 시리얼 / 1주
 * 출처     : 교재 p.41 (실험 1-9), original_code/CH01/CH01-16_SerialReadStringUntil_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: Koreatech
 * 예상 출력:  수신 문자열 :Koreatech /  수신 문자열 길이 :9
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 종료 문자
 * 원본 대비: 굽은 따옴표 → 직선 따옴표. length( ) 공백 제거(동작 동일). 로직 변경 없음.
 *            참고: readStringUntil은 종료 문자가 안 오면 기본 1000ms 기다린 뒤 그때까지 받은 것을 반환.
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

// 무한 반복: 데이터가 있으면 종료 문자까지 한 번에 읽어 출력
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    StringPayload = Serial.readStringUntil(END_CHAR); //수신버퍼에서 커맨드 종료 문자까지 읽음
                                                      // 종료문자 앞까지 반환
    Serial.println(" 수신 문자열 :"+StringPayload); // 수신 문자열 출력
    Serial.println(" 수신 문자열 길이 :"+(String)StringPayload.length()); //수신 문자열 길이 출력
    StringPayload=""; // 수신문자열 초기화
  }
}
