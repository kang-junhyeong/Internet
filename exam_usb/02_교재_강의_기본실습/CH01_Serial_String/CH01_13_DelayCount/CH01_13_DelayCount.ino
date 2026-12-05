/*
 * ==================================================================
 * 코드명   : CH01_13_DelayCount
 * 분류     : [수업] 교재 실험 1-6 기반 (원문 그대로 컴파일됨)
 * 구현 기능: delay(5000)으로 5초마다 1~10 출력 후 정지 (delay = 차단(블로킹) 함수)
 * 장/주차  : 1장 시간 함수 / 1주
 * 출처     : 교재 p.37 (실험 1-6), original_code/CH01/CH01-13_DelayCount_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: Delay 함수 사용 / 1 / 2 / ... / 10  (5초 간격)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 간격, 최대값
 * 원본 대비: 굽은 따옴표 → 직선 따옴표. 5000, 10 을 상수로 뺐음(값 동일). 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long INTERVAL = 5000;  // 출력 간격(ms)
const unsigned char MAX_NUM  = 10;    // 마지막 숫자
// ===== [수정 구간 끝] =====

unsigned char num=0; // 전역변수
boolean Status=true; // 전역변수: true 동안만 출력

// 1회 실행: 제목 출력
void setup() {
  Serial.begin(115200); //시리얼 통신개방, 통신속도 설정
  Serial.println();
  Serial.println("Delay 함수 사용");
}

// 무한 반복: 숫자 출력 후 5초 동안 프로그램 멈춤
void loop() {
  if (Status) {
    if(++num == MAX_NUM) {
      Status=false;
    }
    Serial.println(num);
  }
  delay(INTERVAL); //5초 동안 프로그램 멈춤
}
