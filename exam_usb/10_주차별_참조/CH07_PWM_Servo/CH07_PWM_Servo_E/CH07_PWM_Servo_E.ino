// ============================================================
// CH07 / 패턴 E — 0→90→180→90→0 반복
// [키워드] 서보, 반복, 각도 순환
// [동작] 각도 배열 → 순서대로 write → 대기
// [배선] 서보 신호 D7, 별도 적정 전원 및 공통 GND
// [물리적 배선 — 서보모터 (SG90)]
// 커넥터 케이블 색상 기준:
//   갈색(또는 검정)  → GND
//   빨강            → 5V (NodeMCU VIN 또는 외부 5V)
//   주황(또는 노랑)  → D7(GPIO13)
// [주의] RGB R=D7과 충돌; 서보 사용 시 RGB R 미연결
// [공통] Servo_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "Servo_Common.h"
// GLOBAL: SERVO_PIN, stepDelay
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); myServo.attach(servoPin, 500, 2400)
// LOOP: 각도 배열 → 순서대로 write → 대기 (해당 조건문과 처리 부분 복사).
// [수정] positions 배열/stepDelay 수정.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define SERVO_PIN 13 // [수정] D7

// ===== [1. INCLUDE] =====
#include "Servo_Common.h"


// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const int stepDelay = 500; // 각 위치 대기 시간(ms) — 필요시 조정
// ===== [수정 구간 끝] =====



// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);
  Serial.println("서보 스윕 시작 (0→90→180→90→0 반복)");
}


// ===== [5. LOOP] =====
void loop() {
  // 0° → 90° → 180° → 90° → 0° 순으로 이동
  int positions[] = {0, 90, 180, 90, 0};
  for (int i = 0; i < 5; i++) {
    myServo.write(positions[i]);
    Serial.println("서보 각도: " + String(positions[i]) + "°");
    delay(stepDelay);
  }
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
const int stepDelay = 500; // 각 위치 대기 시간(ms) — 필요시 조정
// ===== [수정 구간 끝] =====


void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);
  Serial.println("서보 스윕 시작 (0→90→180→90→0 반복)");
}

void loop() {
  // 0° → 90° → 180° → 90° → 0° 순으로 이동
  int positions[] = {0, 90, 180, 90, 0};
  for (int i = 0; i < 5; i++) {
    myServo.write(positions[i]);
    Serial.println("서보 각도: " + String(positions[i]) + "°");
    delay(stepDelay);
  }
}

*/
