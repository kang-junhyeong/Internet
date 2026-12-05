/*
 * ==================================================================
 * 코드명   : CH08_05_PIRChangeLED
 * 분류     : [수업] 강의 [실습 3] p.18~20 / 교재 [실험 8-3] p.220~222 (최소 수정)
 * 구현 기능: CHANGE 인터럽트 + ISR 안에서 digitalRead로 RISING/FALLING 구분
 *            HIGH(움직임 감지) → 문자 출력 + LED 켜기 / LOW(출력 지연시간 끝) → 문자 출력 + LED 끄기
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.20, 교재 p.222, original_code/CH08/CH08-05_PIRChangeLED_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력-D4(GPIO2), Vcc-3V, GND-GND / LED: D5(GPIO14)-220Ω-LED(+), LED(-)-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔들고 기다림)
 * 예상 출력:  움직임 감지!!!  →  (출력 지연시간 후) 출력시간종료!!!
 *            (원문 캡처는 MOTION DETECTED!!! / End Duration!!! — 다른 버전 코드 캡처)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀
 * 원본 대비: 강의판 기준. "ICACHE_RAM_ATTR void" → "void IRAM_ATTR"(교재판 형식, deprecated 경고 제거).
 *            강의판 setup 주석 "(RISING 모드)"는 오류 → "(CHANGE 모드)"로 정정(교재와 동일).
 *            ※ISR 안 Serial.println은 원문 유지 — 경고 주석 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

// 하드웨어 ISR (움직임 감지)
void IRAM_ATTR detectsMovement() {
  // [경고] ISR 안 Serial 사용은 원문 유지(권장 안 함). 안전한 플래그 방식은 CH08_07 참고
  if (digitalRead(motionSensorPin) == HIGH) { // RISING에서 인터럽트 발생
    Serial.println( " 움직임 감지!!!");
    digitalWrite(ledPin, HIGH);
  }
  else { // FALLING에서 인터럽트 발생
    Serial.println("출력시간종료!!!");
    digitalWrite(ledPin, LOW);
  }
}

void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정

  // 하드웨어 ISR (CHANGE 모드)   ← 강의 원문 주석은 "(RISING 모드)"(오류)
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, CHANGE);

  pinMode(ledPin, OUTPUT); // LED 핀 출력 설정
  digitalWrite(ledPin, LOW); // LED off
  Serial.begin(115200); // 통신속도 설정
}

void loop() {

}
