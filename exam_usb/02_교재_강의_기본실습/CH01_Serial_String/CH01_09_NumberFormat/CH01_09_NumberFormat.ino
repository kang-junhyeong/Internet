/*
 * ==================================================================
 * 코드명   : CH01_09_NumberFormat
 * 분류     : [수업] 교재 실험 1-2 기반 (원문 그대로 컴파일됨)
 * 구현 기능: 바이트 값 158을 2진수/8진수/10진수/16진수로 시리얼 출력
 * 장/주차  : 1장 시리얼 / 1주
 * 출처     : 교재 p.33 (실험 1-2), original_code/CH01/CH01-09_NumberFormat_BIN_OCT_DEC_HEX_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: BIN : 10011110 / OCT : 236 / DEC : 158 / HEX : 9E
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → num 값
 * 원본 대비: 인쇄본 굽은 따옴표 → 직선 따옴표만 바꿈. 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
unsigned char num=158; // 전역변수 (0~255)
// ===== [수정 구간 끝] =====

// 1회 실행: 진법별 출력
void setup() {
  Serial.begin(115200); //시리얼 통신개방, 통신속도 설정

  Serial.println();
  Serial.print("BIN : ");
  Serial.println(num, BIN); // 2진수 출력
  Serial.print("OCT : ");
  Serial.println(num, OCT); // 8진수 출력
  Serial.print("DEC : ");
  Serial.println(num, DEC); // 10진수 출력
  Serial.print("HEX : ");
  Serial.println(num, HEX); // 16진수 출력
}

// 무한 반복: 할 일 없음
void loop() {

}
