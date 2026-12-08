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
// [공통] 없음 — 아래 코드만 사용 (Servo_Common.h 인라인화 완료)
// [구성] INCLUDE: <Servo.h>
// GLOBAL: SERVO_PIN, servoPin, myServo, stepDelay
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); myServo.attach(servoPin, 500, 2400)
// LOOP: 각도 배열 → 순서대로 write → 대기
// [수정] positions 배열 / stepDelay 수정
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define SERVO_PIN
// 각도 순서 변경     → loop 내 positions[] 배열
// 대기 시간 변경     → stepDelay 변수
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <Servo.h>

// ===== [2. GLOBAL] =====
#define SERVO_PIN 13 // [수정] D7(GPIO13)

const int servoPin = SERVO_PIN;
Servo myServo;

// ===== [시험 수정 구간] =====
const int stepDelay = 500; // [수정] 각 위치 대기 시간(ms) — 필요시 조정
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [수정] attach(핀, 최소펄스, 최대펄스). 500μs=0°, 2400μs=180°
  myServo.attach(servoPin, 500, 2400);
  Serial.println("서보 스윕 시작 (0→90→180→90→0 반복)");
}


// ===== [5. LOOP] =====
void loop() {
  // [수정] 순환할 각도 배열. 원하는 각도로 수정 가능
  int positions[] = {0, 90, 180, 90, 0};
  for (int i = 0; i < 5; i++) {
    myServo.write(positions[i]);
    Serial.println("서보 각도: " + String(positions[i]) + "°");
    delay(stepDelay);
  }
}
