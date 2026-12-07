// ==============================================================
// [CH07 기능 구성표]
// ┌──────────┬─────────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                            │ 분리파일     │
// ├──────────┼─────────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 가변저항 A0 → 서보 각도 0~180°                 │ _A/          │
// │ 패턴 B   │ 시리얼 각도 입력 → 서보 이동                   │ 없음         │
// │ 패턴 C   │ 가변저항 A0 → LED PWM 밝기                     │ 없음         │
// │ 패턴 D   │ 시리얼 R,G,B 입력 → RGB PWM 출력               │ 없음         │
// │ 패턴 E   │ 서보 0→90→180→90→0 반복 스윕                   │ 없음         │
// └──────────┴─────────────────────────────────────────────────┴──────────────┘
// 시험 전략: 가변저항+서보 → 패턴 A  / 시리얼 각도 → 패턴 B
//            LED 밝기 → 패턴 C  / RGB PWM → 패턴 D
// ==============================================================

// CH07_PWM_Servo.ino — PWM·서보 패턴 참조 (7장)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요

// =====================================================================
// [필기 개념]
// ─ analogWrite(pin, 0~1023): PWM 출력. ESP8266 코어 2.x 기본 범위 0~1023.
//     → 코어 3.x는 기본 0~255. analogWriteRange(1023) 명시 권장.
//     → 핀: D1~D8 (D0=GPIO16은 PWM 불가)
//     → 기본 주파수: 1 kHz. analogWriteFreq(500) 으로 변경 가능.
//
// ─ 서보 모터:
//     #include <Servo.h>
//     Servo myServo;
//     myServo.attach(pin, 500, 2400);  // ★ 500~2400 µs (교재 기준)
//     myServo.write(0~180);            // 각도 지정
//     myServo.writeMicroseconds(µs);   // 펄스폭 직접 지정
//     → 핀: D7 (GPIO13) [교재 기준]
//     → 서보 전원: 별도 5V 공급 권장 (NodeMCU 3.3V 핀 과전류 주의)
//
// ─ map(value, fromLow, fromHigh, toLow, toHigh): 값 범위 선형 변환
//     예) map(raw, 0, 1023, 0, 180)  → ADC 값 → 서보 각도
//     예) map(raw, 0, 1023, 0, 1023) → ADC 값 → PWM 밝기 (1:1)
//     주의: 정수 연산 → 소수 버림
//
// ─ 가변저항: 중간 단자 → A0, 양쪽 → 3.3V·GND. analogRead(A0) → 0~1023.
//
// ─ ESP8266 D-라벨 ↔ GPIO:
//     D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// ─ RGB LED (캐소드 공통, 220Ω):
//     R=D1(GPIO5)  G=D2(GPIO4)  B=D3(GPIO0)
// ─ 외부 LED: D5(GPIO14)
// =====================================================================

// ============================================================
// [기능 조립 가이드: 서보 모터 제어]
// 시험 키워드: "서보", "attach", "write", "map", "각도"
//
// [1. INCLUDE]  #include <Servo.h>
// [2. GLOBAL]   const int servoPin = 13;  // D7 — [수정] 다른 핀 가능
//               Servo myServo;
// [3. FUNCTION] 없음
// [4. SETUP]    myServo.attach(servoPin, 500, 2400);  // [유지 권장] 500~2400 µs
// [5. LOOP]     int raw = analogRead(A0);  // 0~1023
//               int pos = map(raw, 0, 1023, 0, 180);
//               myServo.write(pos);
//               delay(20);  // 서보 안정화 대기
//
// [수정 조건] 시리얼 각도 입력:
//   int angle = Serial.readStringUntil('\n').trim().toInt();
//   if (angle < 0) angle=0; if (angle > 180) angle=180;
//   myServo.write(angle);
// [주의] attach(pin, 500, 2400) — 교재 기준 500~2400 µs 범위 필수
//        Timer1 사용 시 analogWrite(PWM) 충돌 — 서보와 Timer1 동시 사용 주의
// ============================================================

// ================================================================
// 패턴 A (메인, compilable)
// 용도: 가변저항(A0) → 서보 각도 제어 (0~180°)
//       ADC raw 값을 시리얼 출력
// 부품: 가변저항 A0, 서보모터 D7(GPIO13)
// 시리얼: 115200
// 인터넷 의존: 없음
// ================================================================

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
const int ledPin = 14;  // D5 (GPIO14) — 외부 LED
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
// 부품: RGB LED R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0)
// 시리얼: 115200 / 줄끝: 새 줄
// ================================================================
/*
// ===== [시험 수정 구간] =====
#define rLedPin 5   // D1 (GPIO5)
#define gLedPin 4   // D2 (GPIO4)
#define bLedPin 0   // D3 (GPIO0)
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
