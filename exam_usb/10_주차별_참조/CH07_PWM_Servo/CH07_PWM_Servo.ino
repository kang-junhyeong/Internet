// ============================================================
// CH07_PWM_Servo — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: 가변저항, 서보, map → CH07_PWM_Servo_A/CH07_PWM_Servo_A.ino
// B: 각도 입력, 서보 → CH07_PWM_Servo_B/CH07_PWM_Servo_B.ino
// C: PWM, 밝기, 가변저항 → CH07_PWM_Servo_C/CH07_PWM_Servo_C.ino
// D: RGB PWM, 콤마, 0~255 → CH07_PWM_Servo_D/CH07_PWM_Servo_D.ino
// E: 서보, 반복, 각도 순환 → CH07_PWM_Servo_E/CH07_PWM_Servo_E.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [핀 요약]
//   서보 신호선 → D7(GPIO13) — analogWrite(PWM) 가능 핀
//   LED 밝기    → D5(GPIO14)
//   RGB R/G/B  → D7/D8/D0 (GPIO13/15/16) — 서보 D7과 R 충돌
//   [주의] D0(GPIO16): PWM 가능하나 Deep Sleep RST 겸용
//
// [analogWrite 범위]
//   코어 2.x 기본: 0~1023 / 코어 3.x 기본: 0~255
//   → analogWriteRange(1023) 또는 analogWriteRange(255) 명시 권장
// ============================================================

#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = 13;  // D7(GPIO13) — 서보 신호선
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


// ================================================================
// 패턴 B (비활성)
// 용도: 시리얼 모니터에서 각도(0~180) 입력 → 서보 이동
//       입력 예: 90  (엔터로 종료)
// 부품: 서보모터 D7(GPIO13)
// 시리얼: 115200 / 줄끝: 새 줄(Newline)
// ================================================================
/*
#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = 13;  // D7
// ===== [수정 구간 끝] =====

Servo myServo;

void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);
  Serial.println("각도 입력 (0~180):");
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    int angle = input.toInt();
    if (angle < 0)   angle = 0;
    if (angle > 180) angle = 180;
    myServo.write(angle);
    Serial.println("서보 이동 → " + String(angle) + "°");
  }
}
*/


// ================================================================
// 패턴 C (비활성)
// 용도: 가변저항(A0) → 외부 LED PWM 밝기 조절
//       raw 0~1023 → analogWrite 0~1023
// 부품: 가변저항 A0, 외부 LED D5(GPIO14)
// 시리얼: 115200
// ================================================================
/*
// ===== [시험 수정 구간] =====
const int ledPin = 14;  // D5(GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);  // 코어 버전 무관하게 0~1023 고정
  pinMode(ledPin, OUTPUT);
  Serial.println("가변저항 → LED 밝기 조절 시작");
}

void loop() {
  int raw = analogRead(A0);         // 0 ~ 1023
  analogWrite(ledPin, raw);         // 밝기 출력
  Serial.println("ADC: " + String(raw));
  delay(50);
}
*/


// ================================================================
// 패턴 D (비활성)
// 용도: 시리얼로 R,G,B 값(0~255) 입력 → RGB LED PWM 출력
//       입력 예: 255,0,128  (콤마 구분)
// 부품: RGB LED R=D7(GPIO13) G=D8(GPIO15) B=D0(GPIO16)
// 시리얼: 115200 / 줄끝: 새 줄
// ================================================================
/*
// ===== [시험 수정 구간] =====
// [주의] 서보 D7과 RGB R=D7 충돌. 서보+RGB 동시 사용 시 RGB R 핀 변경 필요
#define rLedPin 13  // D7(GPIO13) — 서보와 충돌 주의
#define gLedPin 15  // D8(GPIO15)
#define bLedPin 16  // D0(GPIO16)
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(255);  // 0~255 범위로 설정
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWrite(rLedPin, 0);
  analogWrite(gLedPin, 0);
  analogWrite(bLedPin, 0);
  Serial.println("R,G,B 입력 (0~255, 콤마 구분). 예: 255,0,128");
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    // "255,0,128" 파싱
    int c1 = input.indexOf(',');
    int c2 = input.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) {
      Serial.println("형식 오류: R,G,B 로 입력하세요");
      return;
    }
    int r = input.substring(0, c1).toInt();
    int g = input.substring(c1 + 1, c2).toInt();
    int b = input.substring(c2 + 1).toInt();

    // 범위 클리핑
    r = constrain(r, 0, 255);
    g = constrain(g, 0, 255);
    b = constrain(b, 0, 255);

    analogWrite(rLedPin, r);
    analogWrite(gLedPin, g);
    analogWrite(bLedPin, b);
    Serial.println("RGB 설정 → R:" + String(r) + " G:" + String(g) + " B:" + String(b));
  }
}
*/


// ================================================================
// 패턴 E (비활성)
// 용도: 서보 0→90→180→90→0 반복 (delay 기반 스윕)
// 부품: 서보모터 D7(GPIO13)
// 시리얼: 115200
// ================================================================
/*
#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = 13;   // D7
const int stepDelay = 500; // 각 위치 대기 시간(ms) — 필요시 조정
// ===== [수정 구간 끝] =====

Servo myServo;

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
