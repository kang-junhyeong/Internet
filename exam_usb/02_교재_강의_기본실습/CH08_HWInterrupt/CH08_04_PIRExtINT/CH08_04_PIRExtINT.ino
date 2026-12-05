/*
 * ==================================================================
 * 코드명   : CH08_04_PIRExtINT
 * 분류     : [수업] 강의 [실습 2] p.16~17 / 교재 [실험 8-2] ESP8266_PIR_ExtINT p.219~220 (최소 수정)
 * 구현 기능: PIR 출력이 LOW→HIGH(RISING)일 때 하드웨어 인터럽트로 "움직임 감지!!!" 출력, loop는 비어 있음
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.17, 교재 p.220, original_code/CH08/CH08-04_PIRExtINT_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 동작감지 센서 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력-D4(GPIO2), Vcc-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력:  움직임 감지!!!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 센서 핀, 인터럽트 모드
 * 원본 대비: 강의판 "ICACHE_RAM_ATTR void detectsMovement()" → 교재판 "void IRAM_ATTR detectsMovement()"로
 *            (ICACHE_RAM_ATTR도 컴파일은 되나 코어 3.x deprecated 경고). 그 외 로직 동일.
 *            ※ISR 안 Serial.println은 원문 그대로 유지 — 경고 주석 추가 (안전한 방법은 CH08_07/X01 플래그 패턴)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

// 하드웨어 ISR (움직임 감지)
void IRAM_ATTR detectsMovement() {
  // [경고] ISR 안에서 Serial 사용은 권장되지 않음(원문 유지). 출력이 길어지면 리셋/WDT 위험
  //        → 시험에서 안정성이 필요하면 플래그만 세우고 loop에서 출력할 것
  Serial.println( " 움직임 감지!!!");
}

void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정

  // 하드웨어 ISR (RISING 모드)
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);

  Serial.begin(115200); // 통신속도 설정
}

void loop() {

}
