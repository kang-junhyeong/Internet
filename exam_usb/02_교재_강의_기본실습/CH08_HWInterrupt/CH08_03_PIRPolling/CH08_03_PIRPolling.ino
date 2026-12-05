/*
 * ==================================================================
 * 코드명   : CH08_03_PIRPolling
 * 분류     : [수업] 강의 [실습 1] p.13~15 / 교재 [실험 8-1] ESP8266_PIR_Polling p.218~219 (원문 그대로)
 * 구현 기능: PIR 출력을 폴링으로 읽어 이전 LOW → 현재 HIGH 순간(상승 에지)에 "움직임 감지!!!" 출력
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.15, 교재 p.219, original_code/CH08/CH08-03_PIRPolling_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 동작감지 센서 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력-D4(GPIO2), Vcc-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력:  움직임 감지!!!   (원문 캡처는 "MOTION DETECTED!!!" — 다른 버전 코드 캡처)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 센서 핀
 * 원본 대비: 수정 없음(강의판 기준, 교재판과 공백만 다름). 수정 구간 표시만 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

boolean lastPirStatus=LOW; //이전 PIR 상태
boolean currentPirStatus=LOW; //현재 PIR 상태

void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정
  Serial.begin(115200); // 통신속도 설정
}

void loop() {
  currentPirStatus=digitalRead(motionSensorPin); //현재 PIR 센서 상태 읽음
  if(lastPirStatus==LOW && currentPirStatus==HIGH) { //움직임 감지 (LOW to HIGH)
    Serial.println( " 움직임 감지!!!");
  }
  lastPirStatus=currentPirStatus; //이전 PIR 상태를 현재 PIR 상태로 변경
}
