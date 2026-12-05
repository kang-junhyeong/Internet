/*
 * ==================================================================
 * 코드명   : CH01_08_StringObject
 * 분류     : [수업] 교재 p.23 String 객체 예 조각 → 실행 가능한 데모 (원문 오류 수정)
 * 구현 기능: substring(1), toInt()+200, += 결합 결과를 시리얼에 출력
 * 장/주차  : 1장 아두이노 문법(String 클래스) / 1주
 * 출처     : 교재 p.23, original_code/CH01/CH01-08_StringObject_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: oreatech / 300 / pineapple
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 문자열 값
 * 원본 대비: ① 변수명 불일치 masg1(선언) / msg1(사용) → msg1 로 통일 (컴파일 오류)
 *            ② "fruit + = "apple";" 의 + 와 = 사이 공백 제거 → += (컴파일 오류)
 *            ③ 인쇄본 굽은 따옴표 → 직선 따옴표 ④ setup()/Serial.begin 추가, fruit 결과 출력 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
String msg="koreatech"; // 문자열 대입
String msg1="100";      // 문자열 대입  [수정] 원문 masg1
// ===== [수정 구간 끝] =====

// 1회 실행: String 메소드 결과 출력
void setup() {
  Serial.begin(115200);
  Serial.println();

  Serial.println(msg.substring(1)); // 인덱스 1부터 끝까지 → "oreatech"

  int a = msg1.toInt()+200;         // 문자열 "100" → 정수 100, +200 → 300
  Serial.println(a);

  // String 결합은 + 또는 += 연산자 사용
  String fruit="pine";
  fruit += "apple";                 // [수정] 원문 "+ =" (공백) → "+="
  Serial.println(fruit);            // pineapple
}

// 무한 반복: 할 일 없음
void loop() {
}
