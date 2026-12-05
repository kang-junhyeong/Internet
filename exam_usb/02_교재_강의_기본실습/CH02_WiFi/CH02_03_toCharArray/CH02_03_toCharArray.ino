/*
 * ==================================================================
 * 코드명   : CH02_03_toCharArray
 * 분류     : [수업] 강의 2주 p.37~38 [추가] 기반 (원문 그대로 컴파일됨)
 * 구현 기능: String.toCharArray(buf, 크기) — 크기에 널 문자 자리가 포함됨을 보여 줌
 *            (length() 이면 "Hell", length()+1 이면 "Hello")
 * 장/주차  : 2장 [추가] String 변환 / 2주
 * 출처     : 강의 [2주] p.37~38, original_code/CH02/CH02-03_toCharArray_lec.txt (교재 2장에는 없음, 교재판은 CH01_12)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: --------[ toCharArray() 메소드 ]---------------- / Hello 길이 :5 / Hell / Hello / ------------------------
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 버퍼 크기
 * 원본 대비: 변경 없음 (헤더·함수 설명 주석과 수정 구간 표시만 추가).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
char buffer[80]; // 충분히 큰 버퍼를 선언
// ===== [수정 구간 끝] =====

// 1회 실행: 변환 결과 비교 출력
void setup() {
  Serial.begin(115200);
  delay(2000); //2초 지연
  Serial.println("--------[ toCharArray() 메소드 ]----------------");
  String str = "Hello";
  Serial.println(str+" 길이 :"+String(str.length())); // 길이 5 출력
  str.toCharArray(buffer, str.length()); // String을 char 배열로 변환 (널 자리 때문에 4글자만)
  Serial.println(buffer); // Hell 시리얼 모니터에 출력
  str.toCharArray(buffer, str.length()+1); // String을 char 배열로 변환
  Serial.println(buffer); // Hello 시리얼 모니터에 출력
  Serial.println("------------------------");
}

// 무한 반복: 아무것도 하지 않음
void loop() {
// 루프 안에서는 아무것도 하지 않음
}
