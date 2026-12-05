/*
 * ==================================================================
 * 코드명   : CH07_00_MapServoSnippet
 * 분류     : [수업] 강의 7주 p.11~12 / 교재 p.197~199 부분 코드(Servo 선언, map 예시)를 실행 가능한 스케치로 감쌈
 * 구현 기능: 가변저항 ADC 값을 map()으로 0~180(강의 예시)과 0~255(교재 예시)로 변환해 출력,
 *            0~180 값으로 서보 이동
 * 장/주차  : 7장 아날로그 출력 / 7주
 * 출처     : 강의 [7주] p.11~12, 교재 p.197~199
 *            original_code/CH07/CH07-00_MapServoSnippet_lec.txt, CH07-00_MapServoSnippet_book.txt
 * 준비 부품: NodeMCU 1, 10k옴 가변저항 1, SG90 서보 1
 * 라이브러리: Servo(코어 내장)
 * 핀 연결  : 가변저항 와이퍼-A0 (양끝 3V/GND) / 서보 오렌지(신호)-D7(GPIO13), 빨강-3V(또는 VIN 5V), 갈색-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: ADC=512  map(0~180)=90  map(0~255)=127
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 매핑 범위
 * 원본 대비: 원문은 조각(선언·대입문)뿐 → setup()/loop(), 변수 선언, constrain(), attach(…,500,2400), 출력문을 추가.
 *            핵심 문장 adcRValue=analogRead(varR); pwmValue=map(adcRValue,0,1023,0,180); 은 원문 그대로
 *            map()은 입력 범위를 제한하지 않음 → constrain()으로 0~1023 제한 (교재 실험 7-3·7-4 방식)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h> // 서보 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int varR = 0;      // 가변저항 핀 (A0)
const int servoPin = 13; // D7 서보 신호선
// ===== [수정 구간 끝] =====

Servo myServo; // myServo 객체 생성
int adcRValue; // ADC 값
int pwmValue;  // 0~180 매핑 값 (강의 예시)
int pwm255;    // 0~255 매핑 값 (교재 예시)

// 서보·시리얼 초기화
void setup() {
  myServo.attach(servoPin, 500, 2400); // 0도=500us, 180도=2400us
  Serial.begin(115200);
}

// map() 결과 출력 및 서보 이동
void loop() {
  adcRValue=analogRead(varR); // 아날로그 입력 핀으로 읽어 들인 값
  adcRValue=constrain(adcRValue, 0, 1023); // 값을 0~1023으로 제한
  pwmValue=map(adcRValue,0,1023,0,180); // 읽어 들인 값을 0~180사이로 매핑 (강의)
  pwm255=map(adcRValue, 0, 1023, 0, 255); // 읽어 들인 값을 0~255 사이로 매핑 (교재)

  myServo.write(pwmValue); // 0~180도 위치로 서보 이동
  Serial.println("ADC="+(String)adcRValue+"  map(0~180)="+(String)pwmValue+"  map(0~255)="+(String)pwm255);
  delay(200);
}
