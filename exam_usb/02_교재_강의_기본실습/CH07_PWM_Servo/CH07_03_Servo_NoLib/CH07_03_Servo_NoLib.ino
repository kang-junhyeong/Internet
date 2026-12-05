/*
 * ==================================================================
 * 코드명   : CH07_03_Servo_NoLib
 * 분류     : [수업] 교재 실험 7-3 / 강의 7주 [실습3] 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 서보 라이브러리 없이 digitalWrite + delayMicroseconds 로 20ms 주기 펄스를 만들어
 *            가변저항 값(0~1023)에 따라 서보 0~180도 제어 (HIGH 500~2400us)
 * 장/주차  : 7장 아날로그 출력(서보) / 7주
 * 출처     : 교재 p.202~203 (실험 7-3, 스케치명 ESP8266_Servo_Ctrl_NoLibrary), 강의 [7주] p.19~20
 *            original_code/CH07/CH07-03_Servo_NoLib_book.txt, CH07-03_Servo_NoLib_lec.txt
 * 준비 부품: NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1
 * 라이브러리: 없음
 * 핀 연결  : 서보 오렌지(신호)-D7(GPIO13), 빨강(전원)-3V(토크 부족하면 VIN 5V), 갈색/검정-GND
 *            가변저항 1-3V, 2(와이퍼)-A0, 3-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: ADC 값 : 512   (약 20ms마다 → 매우 빠르게 출력됨)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀
 * 원본 대비: 교재본 기준(constrain 포함). 강의본은 전역 adcRValue, constrain 없음 — 동작 동일. 로직 변경 없음
 *            한 주기 = 500 + high + (1900-high) + 600us + 17ms = 20ms
 *            delayMicroseconds() 최대 파라미터 16383 (교재)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int servoPin=13; // D7 서보에 연결된 핀 번호 변수 정의
const int varRPin =0; // 가변저항과 연결된 핀 번호 변수 정의 (A0)
// ===== [수정 구간 끝] =====

// 서보 핀 출력 설정
void setup() {
  pinMode(servoPin, OUTPUT); // servo 핀을 출력으로 설정
  Serial.begin(115200); // 통신속도 설정
}

// 가변저항 값에 비례하는 HIGH 펄스 1주기(20ms) 출력
void loop() {

  int adcRValue=analogRead(varRPin); //아날로그 입력 0번 핀의 가변저항 값 읽음
  adcRValue=constrain(adcRValue,0,1023); // 값을 0~1023으로 제한
  Serial.println("ADC 값 : "+(String)adcRValue);

  // 디지털 출력 신호로 서보 제어
  int highValue=map(adcRValue,0,1023,0,1900); //읽어 들인 값을 0~1900사이로 매핑(us)
  digitalWrite(servoPin, HIGH); // HIGH 출력
  delayMicroseconds(500); //0.5ms=500us
  delayMicroseconds(highValue); //0~1.9ms(0~1900us)
  digitalWrite(servoPin, LOW); // LOW 출력
  delayMicroseconds(1900-highValue); //1.9ms~0(1900us~0)
  delayMicroseconds(600); //0.6ms=600us
  delay(17); //17ms
}
