/*
 * ==================================================================
 * 코드명   : CH09_03_PIRHWTimer1
 * 분류     : [수업] 강의 [실습 3] p.19~21 / 교재 [실험 9-3] p.243~244 (원문 오류 수정)
 * 구현 기능: PIR RISING 인터럽트 → 하드웨어 Timer1을 1초 주기로 시작(TIM_DIV16, 5,000,000틱) →
 *            "Counter : n" 출력, 10초 되면 timer1_disable() + LED 끄기
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 강의 [10주] p.19~21, 교재 p.243~244, original_code/CH09/CH09-03_PIRHWTimer1_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1
 * 라이브러리: 없음 (timer1_* 함수·TIM_* 상수는 ESP8266 코어 내장, #include 불필요)
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND / PIR 출력-D4(GPIO2), Vcc-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력: MOTION DETECTED!!! → Counter : 1 … Counter : 10
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, timeSeconds, TIMER_TICKS
 *            틱 계산: ticks = 주기(초) × 80,000,000 / 분주비 (DIV16: 1초=5,000,000, 최대 8,388,607틱≈1.68초)
 * 원본 대비: 강의판 기준. ★교재판 "#define timeSeconds10"(공백 누락 → 컴파일 에러)는 "#define timeSeconds 10".
 *            Timer1 ISR printCounter에 IRAM_ATTR 추가(진짜 하드웨어 ISR — 교재판과 동일),
 *            "ICACHE_RAM_ATTR void" → "void IRAM_ATTR", motionDetect에 volatile 추가.
 *            ※ISR 안 Serial 출력은 원문 유지 — 경고 주석 추가 (Timer1 ISR 안 Serial은 특히 위험)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // PIR 센서에 연결된 핀 번호 변수 정의

#define timeSeconds 10 // 10초 설정   ← 교재 원문 "#define timeSeconds10"은 에러
#define TIMER_TICKS 5000000 // DIV16(5MHz)에서 1초
// ===== [수정 구간 끝] =====

volatile int count = 0;  // 10초를 카운트하기 위한 변수
volatile boolean motionDetect=false; // 움직임 감지를 저장하는 변수 [수정] volatile 추가

// 움직임이 감지되면 호출되는 인터럽트 서비스 루틴(ISR), 타이머 시작
void IRAM_ATTR detectsMovement() {
  // [경고] ISR 안 Serial 출력은 원문 유지(권장 안 함)
  Serial.println("MOTION DETECTED!!!");
  motionDetect=true; // 움직임 감지

  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 타이머1 초기화 (16분주, 타이머 반복)
  timer1_write(TIMER_TICKS); // 타이머1을 1초로 설정 및 타이머 시작
  count=0; // 타이머 카운터 초기화
}

// 타이머 인터럽트 서비스 루틴(ISR), 10초 체크  [수정] IRAM_ATTR 추가
void IRAM_ATTR printCounter() {
  count++; // 타이머 카운터 증가
  // [경고] Timer1 ISR 안 Serial 출력은 원문 유지(권장 안 함 — CH09_06 플래그 방식이 안전)
  Serial.print("Counter : ");
  Serial.println(count);
  if(count==timeSeconds) { // 설정시간에 도달
    timer1_disable(); // 타이머 해제
    motionDetect=false; // 움직임 감지 종료
  }
}

void setup() {

  pinMode(motionSensorPin, INPUT); //PIR 센서를 입력으로 설정

  // 하드웨어 인터럽트 사용, ISR 지정, 상승에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);

  pinMode(ledPin, OUTPUT); // LED를 출력으로 설정
  digitalWrite(ledPin, LOW); //LED를 오프
  Serial.begin(115200); // 통신속도 설정
  timer1_attachInterrupt(printCounter); // 타이머 ISR 지정
}

void loop() {
  if(motionDetect) {
    digitalWrite(ledPin, HIGH);
  }
  else {
    digitalWrite(ledPin, LOW);
  }
}
