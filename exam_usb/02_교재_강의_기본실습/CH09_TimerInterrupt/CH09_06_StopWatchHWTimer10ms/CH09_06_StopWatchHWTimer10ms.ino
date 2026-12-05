/*
 * ==================================================================
 * 코드명   : CH09_06_StopWatchHWTimer10ms
 * 분류     : [수업] 교재 [실험 9-6] ESP8266_StopWatch_HWTimer_10msTimer p.249~251 (교재 전용, 최소 수정)
 * 구현 기능: 시리얼로 분 값을 입력하면 하드웨어 Timer1(10ms 주기)로 스톱워치 동작,
 *            "countMS==> 분:초.1/100초" 형식으로 출력, 입력한 분에 도달하면 정지
 *            ISR은 countMS 증가 + timerFlag만 (플래그 패턴), 출력은 loop
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 교재 p.249~251, original_code/CH09/CH09-06_StopWatchHWTimer10ms_book.txt
 * 준비 부품: NodeMCU 1 (USB만)
 * 라이브러리: 없음 (timer1_* 코어 내장)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1   (1분 동안 동작)
 * 예상 출력:  수신 문자열 :1 → 1==> 00:00.01 → 2==> 00:00.02 … → 6000==> 01:00.00 (정지)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → TIMER_TICKS (10ms = 50000 @DIV16)
 * 원본 대비: 인쇄본 굽은 따옴표 → 직선 따옴표(전사 단계에서 처리).
 *            수신 문자열에 trim() 추가(\r 제거, "새 줄"이 아닌 "Both NL & CR" 설정 대비).
 *            그 외 원문 그대로. (0 입력 시 첫 틱에 바로 정지 — 원문 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define TIMER_TICKS 50000 // 10ms 설정(5MHz 클럭을 50000개 카운트)
// ===== [수정 구간 끝] =====

unsigned long inputMinute=0; // 입력 분값을 저장하는 변수

volatile unsigned long countMS=0; // 10ms(0.01초)마다 증가
volatile boolean timerFlag=false;

// Timer1 ISR: 10ms마다 카운트 + 플래그
void IRAM_ATTR timerISR() {
  countMS++;  // 10ms마다 증가
  timerFlag=true;
}

void setup() {
   Serial.begin(115200);// 통신속도 설정

   timer1_attachInterrupt(timerISR); // 타이머 ISR
   timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 16분주, 타이머 반복
   timer1_write(TIMER_TICKS); //10ms 설정(5MHz 클럭을 50000개 카운트)
   timer1_disable(); // 타이머 정지
}

void loop(){
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    String StringPayload = Serial.readStringUntil('\n'); // 수신버퍼에서 커맨드 종료
                                                        // 문자까지 읽어 종료문자 앞까지 반환
    StringPayload.trim(); // [추가] \r, 공백 제거
    Serial.println(" 수신 문자열 :"+StringPayload); // 수신 문자열 출력
    inputMinute = StringPayload.toInt(); // 입력 분 값
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 16분주, 타이머 반복
    countMS=0;
  }

  if(timerFlag) {
    unsigned long milliSeconds=countMS%100;
    unsigned long secondsTmp=countMS/100;
    unsigned long seconds=secondsTmp%60;
    unsigned long minutes=secondsTmp/60;

    Serial.print(countMS);
    Serial.print("==> ");

    if(minutes<10) Serial.print("0");
    Serial.print(minutes);
    Serial.print(":");

    if(seconds<10) Serial.print("0");
    Serial.print(seconds);
    Serial.print(".");

    if(milliSeconds<10) Serial.print("0");
    Serial.println(milliSeconds);

    if(minutes == inputMinute) {
      timer1_disable(); // 타이머 정지
    }
    timerFlag=false;
  }
}
