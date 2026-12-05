/*
 * ==================================================================
 * 코드명   : CH07_04_Servo_Lib
 * 분류     : [수업] 교재 실험 7-4 / 강의 7주 [실습4] 기반 (원문 오류 수정: loop 닫는 중괄호 누락)
 * 구현 기능: Servo 라이브러리로 가변저항 값(0~1023)을 0~180도로 매핑해 서보 위치 제어
 * 장/주차  : 7장 아날로그 출력(서보) / 7주
 * 출처     : 교재 p.204 (실험 7-4, 스케치명 ESP8266_Servo_Ctrl_WithLibrary), 강의 [7주] p.21~22
 *            original_code/CH07/CH07-04_Servo_Lib_book.txt, CH07-04_Servo_Lib_lec.txt
 * 준비 부품: NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1
 * 라이브러리: Servo(코어 내장)
 * 핀 연결  : 서보 오렌지(신호)-D7(GPIO13), 빨강(전원)-3V(토크 부족하면 VIN 5V), 갈색/검정-GND
 *            가변저항 1-3V, 2(와이퍼)-A0, 3-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: ADC 값 : 512   (서보 약 90도)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, attach 펄스 범위
 * 원본 대비: 교재본 기준. 교재 인쇄본에 loop() 의 닫는 '}' 가 없음 → 추가 (컴파일 오류 수정)
 *            강의본은 전역변수, constrain 없음, delay(10) — 그 외 동일
 *            attach(pin,500,2400) 명시가 안전 (교재 디폴트 544/2400 설명은 코어 버전에 따라 다름)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h> //서보 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int servoPin=13; // D7 서보에 연결된 핀 번호 변수 정의
const int varRPin =0; // 가변저항과 연결된 핀 번호 변수 정의 (A0)
// ===== [수정 구간 끝] =====

Servo myServo; // myServo 객체 생성

// 서보 초기화
void setup() {
  pinMode(servoPin, OUTPUT); // servo 핀을 출력으로 설정
  myServo.attach(servoPin,500,2400); // servoPin에 연결된 서보모터를 초기화
  Serial.begin(115200); // 통신속도 설정
}

// 가변저항 값 → 각도 → 서보 이동
void loop() {
  int adcRValue=analogRead(varRPin); //아날로그 입력 0번 핀의 가변저항 값 읽음
  adcRValue=constrain(adcRValue,0,1023); // 값을 0~1023으로 제한
  Serial.println("ADC 값 : "+(String)adcRValue);

  // 서보 라이브러리를 이용하여 서보 제어
  int pos=map(adcRValue,0,1023,0,180); //읽어들인 값을 0~180 사이로 매핑
  myServo.write(pos); // 지정된 위치로 서보 이동
  delay(20); // 서보모터가 동작할 시간여유
} // [수정] 교재 원문에 누락된 닫는 중괄호
