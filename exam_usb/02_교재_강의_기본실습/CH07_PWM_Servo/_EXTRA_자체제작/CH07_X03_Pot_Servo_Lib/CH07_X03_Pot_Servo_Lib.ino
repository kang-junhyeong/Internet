/*
 * ==================================================================
 * 코드명   : CH07_X03_Pot_Servo_Lib
 * 분류     : [자체] 보충 — 가변저항 → 서보 (Servo 라이브러리, 떨림 줄인 개선판)
 * 구현 기능: 가변저항 ADC 값을 0~180도로 매핑해 서보 이동.
 *            ADC 평균(8회)으로 잡음 감소, 각도가 DEADBAND 이상 바뀔 때만 이동·출력 (서보 떨림·시리얼 도배 방지)
 * 장/주차  : 7장 아날로그 출력(서보) / 7주
 * 출처     : 자체 제작 (CH07_04_Servo_Lib 응용)
 * 준비 부품: NodeMCU 1, SG90 서보 1, 10k옴 가변저항 1
 * 라이브러리: Servo(코어 내장)
 * 핀 연결  : 서보 오렌지(신호)-D7(GPIO13), 빨강-3V(또는 VIN 5V), 갈색-GND / 가변저항 1-3V, 2-A0, 3-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: ADC: 512 → 각도: 90 도
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, DEADBAND, 각도 범위(ANGLE_MIN/MAX)
 * 원본 대비: 해당 없음 (자체 제작). 교재 원본 그대로는 CH07_04_Servo_Lib
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = D7;   // 서보 신호 핀 (GPIO13)
const int varRPin = A0;    // 가변저항
const int ANGLE_MIN = 0;   // 가변저항 최소일 때 각도
const int ANGLE_MAX = 180; // 가변저항 최대일 때 각도
const int DEADBAND = 2;    // 이 각도 이상 바뀔 때만 이동
// ===== [수정 구간 끝] =====

Servo myServo;     // myServo 객체 생성
int lastPos = -100; // 마지막으로 보낸 각도 (처음엔 무조건 이동하도록)

// 서보 초기화
void setup() {
  myServo.attach(servoPin, 500, 2400); // 0도=500us, 180도=2400us
  Serial.begin(115200);
  Serial.println();
}

// 가변저항 → 각도 → 서보
void loop() {
  int adcRValue = readAverage();                                  // 평균 ADC
  int pos = map(adcRValue, 0, 1023, ANGLE_MIN, ANGLE_MAX);        // 각도로 매핑
  pos = constrain(pos, min(ANGLE_MIN, ANGLE_MAX), max(ANGLE_MIN, ANGLE_MAX));

  if (abs(pos - lastPos) >= DEADBAND) {
    myServo.write(pos); // 지정된 위치로 서보 이동
    lastPos = pos;
    Serial.println("ADC: " + String(adcRValue) + " → 각도: " + String(pos) + " 도");
  }
  delay(20); // 서보 동작 여유 (한 주기 20ms)
}

// ADC 8회 평균 (0~1023)
int readAverage() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(varRPin);
    delay(1);
  }
  return constrain((int)(sum / 8), 0, 1023);
}
