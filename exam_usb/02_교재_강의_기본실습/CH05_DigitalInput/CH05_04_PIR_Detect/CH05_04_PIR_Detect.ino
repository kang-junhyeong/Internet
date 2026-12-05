/*
 * ==================================================================
 * 코드명   : CH05_04_PIR_Detect
 * 분류     : [수업] 강의 5주 PIR [실습 1] 기반 (강의 전용)
 * 구현 기능: PIR 출력이 LOW→HIGH로 바뀌는 순간(상승 에지) "MOTION DETECTED!!!" 출력
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 강의 [5주] 디지털입력 p.8~10 / original_code/CH05/CH05-04_PIR_Detect_lec.txt
 * 준비 부품: NodeMCU 1, PIR 센서 DFRobot SEN0171 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력 - D4(GPIO2), Vcc - 3V3, GND - GND
 * 시리얼   : 115200 bps
 * 입력 예시: 센서 앞에서 손 흔들기
 * 예상 출력: MOTION DETECTED!!!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → PIR 핀
 * 원본 대비: 원문 그대로(변경 없음). SEN0171은 감지 시 HIGH 약 2.3~3초, 무한 반복 트리거.
 *            (HC-SR501이면 전원 후 30~60초 워밍업 필요 — 원문에 없는 일반 지식)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

boolean lastPirStatus=LOW; //이전 PIR 상태
boolean currentPirStatus=LOW; //현재 PIR 상태

// PIR 입력 설정, 시리얼 시작
void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정
  Serial.begin(115200); // 통신속도 설정
}

// 상승 에지(LOW→HIGH)에서 한 번만 출력
void loop() {
  currentPirStatus=digitalRead(motionSensorPin); //현재 PIR 센서 상태 읽음
  if(lastPirStatus==LOW && currentPirStatus==HIGH) { //움직임 감지 (LOW to HIGH)
     Serial.println("MOTION DETECTED!!!");
  }
  lastPirStatus=currentPirStatus; //이전 PIR 상태를 현재 PIR 상태로 변경
}
