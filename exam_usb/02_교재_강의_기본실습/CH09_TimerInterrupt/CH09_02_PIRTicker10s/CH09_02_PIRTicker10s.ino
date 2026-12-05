/*
 * ==================================================================
 * 코드명   : CH09_02_PIRTicker10s
 * 분류     : [수업] 강의 [실습 2] p.17~18 / 교재 [실험 9-2] p.240~242 (최소 수정)
 * 구현 기능: PIR RISING 하드웨어 인터럽트로 움직임 감지 → Ticker 1초 타이머 시작 →
 *            "Counter : n" 출력, 10초가 되면 타이머 종료 + LED 끄기 (그동안 LED 켜짐)
 *            10초 안에 다시 감지되면 count=0으로 다시 10초
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 강의 [10주] p.17~18, 교재 p.241~242, original_code/CH09/CH09-02_PIRTicker10s_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1
 * 라이브러리: Ticker (ESP8266 코어 내장, 설치 불필요)
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND / PIR 출력-D4(GPIO2), Vcc-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력:  움직임 감지!!! → Counter : 1 … Counter : 10 (LED 꺼짐)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, timeSeconds(켜짐 시간)
 * 원본 대비: 강의판 기준. motionDetect에 volatile 추가(교재판과 동일),
 *            "ICACHE_RAM_ATTR void" → "void IRAM_ATTR"(deprecated 경고 제거), 두 줄로 나뉜 attachInterrupt 한 줄로.
 *            ※ISR 안 Serial.println / timer2.attach 호출은 원문 유지 — 경고 주석 추가(안전판: CH09_07 플래그 구조)
 *            ※교재판처럼 printCounter에 IRAM_ATTR을 붙이면 자동 프로토타입이 안 되어 "'printCounter' was not
 *              declared" 컴파일 에러(실제 확인) → 붙이려면 함수 선언을 위에 추가해야 함
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "Ticker.h" // Ticker 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // PIR 센서에 연결된 핀 번호 변수 정의

#define timeSeconds 10 // 10초 설정
// ===== [수정 구간 끝] =====

Ticker timer2; // Ticker 객체 생성
volatile int count = 0;  // 10초를 카운트하기 위한 변수
volatile boolean motionDetect=false; // 움직임 감지를 저장하는 변수 [수정] volatile 추가

// 움직임이 감지되면 호출되는 인터럽트 서비스 루틴(ISR), 타이머 시작
void IRAM_ATTR detectsMovement() {
  // [경고] 하드웨어 ISR 안 Serial·Ticker attach 호출은 원문 유지(권장 안 함 — 플래그 방식이 안전)
  Serial.println( " 움직임 감지!!!");
  motionDetect=true;

  // 1초 타이머 시작
  timer2.attach(1, printCounter); // 1초 타이머 시작
  count=0; // 타이머 카운터 초기화
}

// 타이머 인터럽트 서비스 루틴(ISR), 10초 체크 (Ticker 콜백)
void printCounter() {
  count++;
  Serial.print("Counter : ");
  Serial.println(count);
  if(count==timeSeconds) { //설정시간에 도달
    timer2.detach(); // 타이머 종료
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
}

void loop() {
  if(motionDetect) {
    digitalWrite(ledPin, HIGH);
  }
  else {
    digitalWrite(ledPin, LOW);
  }
}
