// ============================================================
// CH07 / 패턴 B — 시리얼 각도만큼 서보 이동
// [키워드] 각도 입력, 서보
// [동작] 입력 → toInt → 범위 제한 → write
// [배선] 서보 신호 D7, 별도 적정 전원 및 공통 GND
// [물리적 배선 — 서보모터 (SG90)]
// 커넥터 케이블 색상 기준:
//   갈색(또는 검정)  → GND
//   빨강            → 5V (NodeMCU VIN 또는 외부 5V)
//   주황(또는 노랑)  → D7(GPIO13)
// [주의] RGB R=D7과 충돌; 서보 사용 시 RGB R 미연결
// [공통] 없음 — 아래 코드만 사용 (Servo_Common.h 인라인화 완료)
// [구성] INCLUDE: <Servo.h>
// GLOBAL: SERVO_PIN, servoPin, myServo
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); myServo.attach(servoPin, 500, 2400)
// LOOP: 입력 → toInt → 범위 제한 → write
// [수정] 각도 범위와 입력원 변경
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define SERVO_PIN
// 각도 범위 변경     → if (angle < 0) / if (angle > 180)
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
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [수정] attach(핀, 최소펄스, 최대펄스). 500μs=0°, 2400μs=180°
  myServo.attach(servoPin, 500, 2400);
  Serial.println("각도 입력 (0~180):");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    // [예시] "90\n" 입력 → trim() → "90" → toInt() → 90 → 90°
    String input = Serial.readStringUntil('\n');
    input.trim();
    int angle = input.toInt();
    if (angle < 0)   angle = 0;    // [수정] 최소 각도 클리핑
    if (angle > 180) angle = 180;  // [수정] 최대 각도 클리핑
    myServo.write(angle);
    Serial.println("서보 이동 → " + String(angle) + "°");
  }
}
