// ================================================================
// 코드명   : CH07_PWM_Servo_A
// 용도     : 가변저항(A0) → 서보 각도 0~180° 제어
// 원본     : CH07_PWM_Servo.ino 패턴 A
// 수정할곳 : servoPin(13→다른 핀), map 범위
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: 가변저항 → 서보 각도]
// 시험 키워드: "서보", "attach", "map", "가변저항"
//
// [1. INCLUDE]  #include <Servo.h>
// [2. GLOBAL]   const int servoPin = 13;  // D7 — [수정] 가능
//               Servo myServo;
// [3. FUNCTION] 없음
// [4. SETUP]    myServo.attach(servoPin, 500, 2400);  // [유지 권장]
// [5. LOOP]     raw = analogRead(A0); pos = map(raw, 0, 1023, 0, 180);
//               myServo.write(pos); delay(20);
//
// [수정 조건] 시리얼 각도 입력: readStringUntil → toInt() → write(angle)
// [결합] LoRa 수신 각도: myServo.write(loraAngle.toInt());
// [주의] attach(pin, 500, 2400) 교재 기준 필수
//        Timer1 사용 시 analogWrite(PWM) 충돌 주의
// ============================================================

#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = 13;  // D7 (GPIO13) — 서보 신호선
// ===== [수정 구간 끝] =====

Servo myServo;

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
