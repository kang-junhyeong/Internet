/*
 * ==================================================================
 * 코드명   : CH05_05_PIR_LED
 * 분류     : [수업] 강의 5주 PIR [실습 2] / 교재 실험 5-4 기반 (교재 오타 수정)
 * 구현 기능: PIR 상승 에지에서 문자 출력 + LED 켜기, 하강 에지(출력시간 종료)에서 LED 끄기
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 강의 [5주] 디지털입력 p.11~12, 교재 p.157~158 (실험 5-4)
 *            original_code/CH05/CH05-05_PIR_LED_lec.txt, CH05-05_PIR_LED_book.txt
 * 준비 부품: NodeMCU 1, PIR SEN0171 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력 - D4(GPIO2), Vcc - 3V3, GND - GND / D5(GPIO14) - 220Ω - LED - GND (정논리)
 * 시리얼   : 115200 bps
 * 입력 예시: 센서 앞에서 움직이기
 * 예상 출력: MOTION DETECTED!!!  →(약 2.3~3초 뒤)  출력시간종료!!!  ======================
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀
 * 원본 대비: 강의판 기준(메시지 "MOTION DETECTED!!!"/"출력시간종료!!!"). 교재판 메시지는 "움직임 감지!!!"/"출력시간 종료!!!".
 *            교재판의 "booleanlastPirStatus", "booleancurrentPirStatus"(공백 누락 → 컴파일 오류)는
 *            강의판처럼 "boolean lastPirStatus" 로 정상. 교재 프로그램명 "MagneticSensor"는 오기. 로직 동일.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의
// ===== [수정 구간 끝] =====

boolean lastPirStatus=LOW; //이전 PIR 상태
boolean currentPirStatus=LOW; //현재 PIR 상태

// PIR 입력, LED 출력 설정, 시리얼 시작
void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정
  pinMode(ledPin, OUTPUT); // LED 핀 출력 설정
  digitalWrite(ledPin, LOW); // LED off
  Serial.begin(115200); // 통신속도 설정
}

// 상승 에지 → LED ON, 하강 에지 → LED OFF
void loop() {
  currentPirStatus=digitalRead(motionSensorPin); //현재 PIR 센서 상태 읽음

  if(lastPirStatus==LOW && currentPirStatus==HIGH) { //움직임 감지 (LOW to HIGH)
    Serial.println("MOTION DETECTED!!!");
    digitalWrite(ledPin, HIGH);   // LED 켜기
  }
  if(lastPirStatus==HIGH && currentPirStatus==LOW) { //출력시간종료 (HIGH to LOW)
    Serial.println("출력시간종료!!!");
    Serial.println("======================");
    digitalWrite(ledPin, LOW);   // LED 끄기
  }

  lastPirStatus=currentPirStatus; //이전 PIR 상태를 현재 PIR 상태로 변경
}
