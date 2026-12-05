/*
 * ==================================================================
 * 코드명   : CH01_14_MillisCount
 * 분류     : [수업] 교재 실험 1-7 기반 (원문 그대로 컴파일됨)
 * 구현 기능: millis() 시간 차로 5초마다 1~10 출력 후 정지 (논블로킹 — 그 사이 다른 일 가능)
 * 장/주차  : 1장 시간 함수 / 1주
 * 출처     : 교재 p.38~39 (실험 1-7), original_code/CH01/CH01-14_MillisCount_book.txt
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: millis 함수 사용 / 1 / 2 / ... / 10  (부팅 약 5초 후부터 5초 간격)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 간격, 최대값
 * 원본 대비: 굽은 따옴표·인쇄체 〉 → 직선 기호. 5000, 10 을 상수로 뺐음(값 동일). 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long INTERVAL = 5000;  // 출력 간격(ms)
const unsigned char MAX_NUM  = 10;    // 마지막 숫자
// ===== [수정 구간 끝] =====

unsigned char num=0; // 전역변수
boolean Status=true; // 전역변수
unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수(초기값 0)

// 1회 실행: 제목 출력
void setup() {
  Serial.begin(115200); //시리얼 통신개방, 통신속도 설정
  Serial.println();
  Serial.println("millis 함수 사용");
}

// 무한 반복: 5초가 지났을 때만 숫자 출력 (멈추지 않음)
void loop() {
  if (Status) {
    if (millis() - lastTime > INTERVAL) { // 시간 차를 이용하여 5초가 지났는지 확인
      lastTime = millis(); // 현재시간을 이전시간에 저장

      if(++num == MAX_NUM) {
        Status=false;
      }
      Serial.println(num);
    }
  }
  // 여기에 다른 작업(시리얼 수신, LED 점멸 등)을 넣어도 멈추지 않고 함께 실행됨
}
