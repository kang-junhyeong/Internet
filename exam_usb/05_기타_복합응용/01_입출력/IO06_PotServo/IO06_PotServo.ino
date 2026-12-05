/*
 * ==================================================================
 * 코드명   : IO06_PotServo
 * 분류     : [자체] 복합 응용 (교재 실험 7-4 가변저항→서보 정리판)
 * 구현 기능: 가변저항(A0) 위치에 따라 서보(D7) 각도 제어 (ANGLE_MIN ~ ANGLE_MAX)
 *            각도가 ANGLE_STEP 이상 바뀔 때만 서보 이동 + 시리얼 출력 (떨림 방지)
 *            시리얼에 숫자(0~180)를 입력하면 수동 모드로 그 각도 고정, A 입력 시 다시 가변저항 모드
 * 장/주차  : 6장 아날로그 입력 + 7장 서보 / 복합
 * 출처     : 자체 제작 (참고: CH07_04_Servo_Lib — attach(13,500,2400), map 0~180)
 * 준비 부품: NodeMCU 1, 가변저항(10kΩ) 1, 서보 SG90 1
 * 라이브러리: Servo (ESP8266 코어 내장)
 * 핀 연결  :
 *   | 부품      | 부품 핀           | NodeMCU        |
 *   |-----------|-------------------|----------------|
 *   | 가변저항  | 양 끝 / 가운데    | 3V3, GND / A0  |
 *   | 서보 SG90 | 주황(신호)        | D7 (GPIO13)    |
 *   |           | 빨강(+) / 갈색(-) | VIN(5V) / GND  |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (가변저항 돌림)  /  90  /  A
 * 예상 출력: [POT] ADC 512 → 각도 90
 *            [수동] 각도 90 고정 (A 입력 시 가변저항 모드)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, ANGLE_MIN/MAX, ANGLE_STEP
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h> // 서보 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int servoPin = 13;      // D7 서보 신호
const int varRPin = 0;        // A0 가변저항
const int ANGLE_MIN = 0;      // 최소 각도
const int ANGLE_MAX = 180;    // 최대 각도
const int ANGLE_STEP = 2;     // 이 각도 이상 변할 때만 이동
// ===== [수정 구간 끝] =====

Servo myServo;                // 서보 객체
int lastAngle = -100;         // 마지막 각도
boolean manualMode = false;   // true: 시리얼 수동 각도

void setup() {
  Serial.begin(115200);
  myServo.attach(servoPin, 500, 2400);  // 펄스 500~2400us (SG90)
  Serial.println();
  Serial.println("===== 가변저항 → 서보 각도 =====");
  Serial.println("숫자(0~180): 수동 각도, A: 가변저항 모드");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "A") {
      manualMode = false;
      lastAngle = -100;
      Serial.println("가변저항 모드");
    } else if (rcvString.length() > 0 && isDigit(rcvString[0])) {
      int angle = constrain(rcvString.toInt(), 0, 180);
      manualMode = true;
      myServo.write(angle);
      Serial.println("[수동] 각도 " + String(angle) + " 고정 (A 입력 시 가변저항 모드)");
    } else if (rcvString.length() > 0) {
      Serial.println("잘못된 입력: " + rcvString);
    }
  }

  // 2) 가변저항 → 각도
  if (!manualMode) {
    int adcRValue = analogRead(varRPin);
    int angle = map(adcRValue, 0, 1023, ANGLE_MIN, ANGLE_MAX);
    angle = constrain(angle, min(ANGLE_MIN, ANGLE_MAX), max(ANGLE_MIN, ANGLE_MAX));
    if (abs(angle - lastAngle) >= ANGLE_STEP) {
      lastAngle = angle;
      myServo.write(angle);
      Serial.println("[POT] ADC " + String(adcRValue) + " → 각도 " + String(angle));
    }
  }
  delay(20);                  // 서보 동작 여유
}
