// ============================================================
// CH07 / 패턴 A — A0 값으로 0~180도 서보 제어
// [키워드] 가변저항, 서보, map
// [동작] ADC → map → write
// [배선] 가변저항 A0; 서보 신호 D7, 별도 적정 전원 및 공통 GND
// [공통] Servo_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "Servo_Common.h"
// GLOBAL: SERVO_PIN
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); myServo.attach(servoPin, 500, 2400)
// LOOP: ADC → map → write (해당 조건문과 처리 부분 복사).
// [수정] map 범위/핀 변경. A0 입력범위 확인.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define SERVO_PIN 13 // [수정] D7

// ===== [1. INCLUDE] =====
#include "Servo_Common.h"


// ===== [시험 수정 구간] =====
// ===== [수정 구간 끝] =====



// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);  // 500~2400 µs (교재 기준)
  Serial.println("가변저항 → 서보 제어 시작");
}


// ===== [5. LOOP] =====
void loop() {
  int raw = analogRead(A0);               // 0 ~ 1023
  int pos = map(raw, 0, 1023, 0, 180);   // 각도 변환
  myServo.write(pos);
  Serial.println("ADC 값 : " + String(raw) + "  각도 : " + String(pos));
  delay(20);
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define SERVO_PIN 13 // [수정] D7
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <Servo.h>
#ifndef SERVO_PIN
#define SERVO_PIN 13 // D7
#endif
const int servoPin = SERVO_PIN;
Servo myServo;


// ===== [시험 수정 구간] =====
// ===== [수정 구간 끝] =====


void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);  // 500~2400 µs (교재 기준)
  Serial.println("가변저항 → 서보 제어 시작");
}

void loop() {
  int raw = analogRead(A0);               // 0 ~ 1023
  int pos = map(raw, 0, 1023, 0, 180);   // 각도 변환
  myServo.write(pos);
  Serial.println("ADC 값 : " + String(raw) + "  각도 : " + String(pos));
  delay(20);
}

*/
