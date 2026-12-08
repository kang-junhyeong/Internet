// ============================================================
// CH07 / 패턴 A — A0 값으로 0~180도 서보 제어
// [키워드] 가변저항, 서보, map
// [동작] ADC → map → write
// [배선] 가변저항 A0; 서보 신호 D7, 별도 적정 전원 및 공통 GND
// [물리적 배선 — 가변저항 (3핀)]
// 노브가 위를 향하고 단자가 나를 바라볼 때, 왼쪽부터:
//   왼쪽 단자          → 3.3V
//   가운데 단자(와이퍼) → A0
//   오른쪽 단자        → GND
// [주의] NodeMCU 보드 ADC는 내부 분압기 포함 → 3.3V 직접 연결 가능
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
// LOOP: ADC → map → write
// [수정] map 범위/핀 변경, A0 입력범위 확인
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define SERVO_PIN
// 각도 범위 변경     → map(raw, 0, 1023, 0, 180) 의 마지막 두 인자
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
  Serial.println("가변저항 → 서보 제어 시작");
}


// ===== [5. LOOP] =====
void loop() {
  int raw = analogRead(A0);               // [예시] 0 ~ 1023
  int pos = map(raw, 0, 1023, 0, 180);   // [수정] 각도 변환 (0~180)
  myServo.write(pos);
  Serial.println("ADC 값 : " + String(raw) + "  각도 : " + String(pos));
  delay(20);
}
