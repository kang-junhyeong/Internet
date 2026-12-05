/*
 * ==================================================================
 * 코드명   : CH01_12_StringToCharArray
 * 분류     : [수업] 교재 실험 1-5 기반 (원문 그대로 컴파일됨)
 * 구현 기능: String → 문자 배열 변환 (toCharArray, 널 문자 자리 때문에 length()+1)
 * 장/주차  : 1장 아두이노 문법(String ↔ char[]) / 1주
 * 출처     : 교재 p.36 (실험 1-5), original_code/CH01/CH01-12_StringToCharArray_book.txt
 *            (같은 내용의 강의판 = 2주 [추가] CH02_03_toCharArray / c_str 판 = CH02_04_c_str)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: String 출력 : Koreatech / String 길이 출력 : 9 / 문자 배열 출력 : Koreatech / 문자 배열 길이 출력 : 9
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 문자열, 버퍼 크기
 * 원본 대비: 굽은 따옴표 → 직선 따옴표만 바꿈. 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
String p="Koreatech"; // String
char payLoad[50];  // 문자 배열 (문자열 길이 + 1 이상이어야 함)
// ===== [수정 구간 끝] =====

// 1회 실행: 변환 전후 값과 길이 출력
void setup() {
  Serial.begin(115200); //시리얼 통신개방, 통신속도 설정

  Serial.println();
  Serial.println(" String 출력 : "+p);
  Serial.println(" String 길이 출력 : "+(String)p.length());

  p.toCharArray(payLoad, p.length()+1); // String을 문자 배열로 변환, 널 문자 추가를 위해 +1
  Serial.println(" 문자 배열 출력 : "+(String)payLoad);
  Serial.println(" 문자 배열 길이 출력 : "+(String)strlen(payLoad));
}

// 무한 반복: 할 일 없음
void loop() {

}
