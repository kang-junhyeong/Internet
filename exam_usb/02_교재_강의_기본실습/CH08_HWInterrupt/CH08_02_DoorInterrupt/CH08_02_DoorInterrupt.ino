/*
 * ==================================================================
 * 코드명   : CH08_02_DoorInterrupt
 * 분류     : [수업] 강의 p.5 / 교재 p.213 그림 8.3 인터럽트 방식 개념도 기반 (개념 조각 → 실행 데모로 보완)
 * 구현 기능: 자석스위치 상태가 바뀔 때(CHANGE)만 ISR doorChange()가 실행되어 플래그를 세우고,
 *            loop는 플래그가 있을 때만 문 열림/닫힘 출력 + LED 표시 (계속 읽을 필요 없음)
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.5, 교재 p.213, original_code/CH08/CH08-02_DoorInterrupt_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, 자석스위치 1, 220Ω 2, LED 1
 * 라이브러리: 없음
 * 핀 연결  : 3V-220Ω-D5(GPIO14)-자석스위치-GND (220Ω 풀업, 내부 풀업도 켬)
 *            LED: D6(GPIO12)-220Ω-LED-GND  ※교재 "LED(3번)"은 핀 설명이 없어 D6로 배정
 * 시리얼   : 115200 bps
 * 입력 예시: (자석을 떼었다 붙임)
 * 예상 출력: Door is open !!!  /  Door is closed !!!  (바뀔 때 한 번씩만)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀
 * 원본 대비: 원문은 doorChange() 본문이 "........."로 생략되고 attachInterrupt 없음(실행 불가)
 *            → ISR은 플래그만 세우고(volatile), attachInterrupt(..., CHANGE) 추가.
 *            원문에서 취소선 처리된 digitalRead 줄은 loop가 아니라 "변화가 있을 때만" 실행되도록 이동.
 *            리드스위치 떨림(채터링) 대비 50ms 무시 구간 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int doorPin = 14;            // D5(GPIO14) 자석스위치
const int ledPin  = 12;            // D6(GPIO12) LED
const unsigned long DEBOUNCE_MS = 50;  // 채터링 무시 시간(ms)
// ===== [수정 구간 끝] =====

volatile boolean doorChanged = false;  // ISR → loop 플래그

// [인터럽트 서비스 루틴(ISR)] 상태 변화가 발생되면 ISR으로 분기하여 처리
void IRAM_ATTR doorChange(void){
  doorChanged = true;   // 플래그만 세움 (Serial 금지)
}

void setup() {
  Serial.begin(115200);              // 통신속도 설정
  pinMode(doorPin, INPUT_PULLUP);    // 자석스위치 입력
  pinMode(ledPin, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(doorPin), doorChange, CHANGE); // 열림·닫힘 모두 감지
  doorChanged = true;                // 시작 시 현재 상태 한 번 출력
}

void loop() {
  static unsigned long lastChange = 0;
  if (doorChanged && millis() - lastChange >= DEBOUNCE_MS) {
    doorChanged = false;
    lastChange = millis();

    boolean doorStatus=digitalRead(doorPin); // 변화가 있을 때만 읽음

    if(doorStatus) { // 자석스위치가 떨어져 있으면
      digitalWrite(ledPin,HIGH); // LED 켜기
      Serial.println("Door is open !!!");
    }
    else // 자석스위치가 붙어 있으면
    {
      digitalWrite(ledPin,LOW); // LED 끄기
      Serial.println("Door is closed !!!");
    }
  }
  // 여기서 다른 작업을 자유롭게 할 수 있음 (폴링과의 차이)
}
