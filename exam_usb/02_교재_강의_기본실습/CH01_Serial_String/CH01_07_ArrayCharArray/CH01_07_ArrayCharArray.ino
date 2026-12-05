/*
 * ==================================================================
 * 코드명   : CH01_07_ArrayCharArray
 * 분류     : [수업] 교재 p.22 배열·문자 배열 예 조각 → 실행 가능한 데모로 만든 것
 * 구현 기능: int 배열 합계, 문자 배열 선언/크기(sizeof)/길이(strlen) 확인 결과를 시리얼에 출력
 * 장/주차  : 1장 아두이노 문법(파생 자료형) / 1주
 * 출처     : 교재 p.22, original_code/CH01/CH01-07_ArrayCharArray_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: sum = 150 / Str4 = arduino / sizeof(Str4) = 8 / strlen(Str4) = 7 / Str1 = hello
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 배열 값
 * 원본 대비: 원문은 setup 없는 조각. for문의 i가 선언되지 않아 컴파일 오류 → int i 선언 추가.
 *            결과 확인용 Serial 출력과 Str1 사용 예(strcpy) 추가.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
int ages[5]={10,20,30,40,50};   // 정수 배열 (원소 5개)
// ===== [수정 구간 끝] =====

char Str1[15];            // 문자 배열선언 (최대 14글자 + 널 문자)
char Str4[ ] = "arduino"; // 문자열상수로 초기화 → 널 문자 포함 크기 8

// 1회 실행: 배열 합계와 문자 배열 정보 출력
void setup() {
  Serial.begin(115200);
  Serial.println();

  // [예] 배열 — 원문 그대로 + int i 선언
  int sum=0;
  for(int i=0;i<5;i++)      // [수정] 원문은 i 미선언
    sum+=ages[i];
  Serial.println("sum = " + (String)sum);                 // 150

  // [예] 문자 배열
  Serial.println("Str4 = " + (String)Str4);               // arduino
  Serial.println("sizeof(Str4) = " + (String)sizeof(Str4)); // 8 (널 문자 포함)
  Serial.println("strlen(Str4) = " + (String)strlen(Str4)); // 7 (널 문자 제외)

  strcpy(Str1, "hello");                                    // [추가] Str1 사용 예
  Serial.println("Str1 = " + (String)Str1);               // hello
}

// 무한 반복: 할 일 없음
void loop() {
}
