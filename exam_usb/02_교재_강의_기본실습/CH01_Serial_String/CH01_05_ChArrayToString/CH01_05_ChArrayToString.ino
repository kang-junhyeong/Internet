/*
 * ==================================================================
 * 코드명   : CH01_05_ChArrayToString
 * 분류     : [수업] 강의 1주 p.15 (ESP8266_SerialMonitor_ChArraytoString) / 교재 p.25 코드 박스 기반
 * 구현 기능: 문자 배열(char*, char[])을 (String) 캐스팅으로 String으로 바꾸고 + 로 결합해 출력
 * 장/주차  : 1장 아두이노 문법(문자열) / 1주
 * 출처     : 강의 [1주] p.15, 교재 p.25 / 그림 1.23 p.30,
 *            original_code/CH01/CH01-05_ChArrayToString_lec.txt, CH01-05_ChArrayToString_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps (보드와 시리얼 모니터 속도 일치 — 강의 빨간 박스 강조)
 * 입력 예시: 없음
 * 예상 출력: korea / tech / koreatech100
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 문자열 값
 * 원본 대비: 강의판(setup 포함)을 기준으로 함. 교재 p.25는 같은 5줄을 setup 없이 쓴 조각(내용 동일).
 *            원문 캡처에는 korea / tech 줄도 찍혀 있으나 보이는 코드엔 그 출력이 없음
 *            → 캡처와 맞추려고 a, b를 각각 출력하는 2줄 추가([보완] 표시). 화면 밖이던 loop() 본문은 빈 함수로 둠.
 *            char *p="korea" 는 C++ 경고 방지를 위해 const char* 로 바꿈(동작 동일).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char *p="korea";   // 문자 포인터 (원문: char *p)
char q[]="tech";          // 문자 배열
// ===== [수정 구간 끝] =====

// 1회 실행: 변환·결합 결과 출력
void setup() {
  Serial.begin(115200);

  Serial.println();
  String a=(String)p;   // 문자 포인터 → String
  String b=(String)q;   // 문자 배열 → String

  Serial.println(a);    // [보완] 캡처의 "korea" 줄
  Serial.println(b);    // [보완] 캡처의 "tech" 줄
  Serial.println(a+b+(String)100);  // koreatech100
}

// 무한 반복: 할 일 없음 (원문 화면 밖)
void loop() {
}
