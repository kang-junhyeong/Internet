/*
 * ==================================================================
 * 코드명   : CH08_01_DoorPolling
 * 분류     : [수업] 강의 p.4 / 교재 p.212 그림 8.2 폴링 방식 기반 (loop 조각 → 실행 가능하게 보완)
 * 구현 기능: 자석스위치 상태를 loop에서 계속 읽어(폴링) 문 열림/닫힘 출력 + LED 표시(교재판)
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.4, 교재 p.212, original_code/CH08/CH08-01_DoorPolling_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, 자석스위치(리드스위치) 1, 220Ω 2, LED 1
 * 라이브러리: 없음
 * 핀 연결  : 3V-220Ω-D5(GPIO14)-자석스위치-GND (220Ω 풀업, 내부 풀업도 켬)
 *            LED: D6(GPIO12)-220Ω-LED(+)-LED(-)-GND  ※교재 "LED(3번)"은 핀 설명이 없어 D6로 배정
 * 시리얼   : 115200 bps
 * 입력 예시: (자석을 떼었다 붙임)
 * 예상 출력: Door is open !!!  (0.5초마다 반복)  /  Door is closed !!!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 출력 주기
 * 원본 대비: 원문은 loop()만 있음 → doorPin/ledPin 선언·setup() 추가.
 *            폴링이 너무 빨라 시리얼이 넘치지 않도록 loop 끝에 delay(PRINT_DELAY) 추가.
 *            붙으면 LOW(닫힘), 떨어지면 HIGH(열림) — 원문 논리 그대로
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int doorPin = 14;            // D5(GPIO14) 자석스위치
const int ledPin  = 12;            // D6(GPIO12) LED (교재 "LED(3번)" 자리)
const int PRINT_DELAY = 500;       // 출력 간격(ms) — 원문에는 없음
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);              // 통신속도 설정
  pinMode(doorPin, INPUT_PULLUP);    // 자석스위치 입력 (외부 220Ω 풀업 + 내부 풀업)
  pinMode(ledPin, OUTPUT);           // LED 출력
  digitalWrite(ledPin, LOW);
}

void loop() {

  boolean doorStatus=digitalRead(doorPin); // 자석스위치 상태를 읽음 (폴링방식)

  if(doorStatus) { // 자석스위치가 떨어져 있으면
    digitalWrite(ledPin,HIGH); // LED에 HIGH 출력(LED 켜기)
    Serial.println("Door is open !!!");
  }
  else // 자석스위치가 붙어 있으면
  {
    digitalWrite(ledPin,LOW); // LED에 LOW 출력(LED 끄기)
    Serial.println("Door is closed !!!");
  }
  delay(PRINT_DELAY); // [추가] 시리얼 출력 폭주 방지
}
