/*
 * ==================================================================
 * 코드명   : CH07_X02_Serial_ServoAngle
 * 분류     : [자체] 보충 — 시리얼로 서보 각도(0~180) 지정
 * 구현 기능: 시리얼로 0~180 숫자를 받아 서보를 해당 각도로 이동 (범위 밖은 제한, 숫자 아님은 무시)
 *            추가 명령: L(0도) / C(90도) / R(180도) / ?(현재 각도)
 * 장/주차  : 7장 아날로그 출력(서보) / 7주
 * 출처     : 자체 제작 (CH07_04_Servo_Lib 의 attach(…,500,2400)/write 구조)
 * 준비 부품: NodeMCU 1, SG90 서보 1
 * 라이브러리: Servo(코어 내장)
 * 핀 연결  : 서보 오렌지(신호)-D7(GPIO13), 빨강-3V(토크 부족·떨림 시 VIN 5V), 갈색-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 90   /   0   /   180   /   L   /   C   /   R   /   ?
 * 예상 출력: 서보 각도 : 90 도
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → servoPin, 펄스 범위, 시작 각도
 * 원본 대비: 해당 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Servo.h>

// ===== [시험 수정 구간] =====
const int servoPin = D7;     // 서보 신호 핀 (GPIO13)
const int SERVO_MIN_US = 500;   // 0도 펄스 폭(us)
const int SERVO_MAX_US = 2400;  // 180도 펄스 폭(us)
const int START_ANGLE = 90;     // 시작 각도
// ===== [수정 구간 끝] =====

Servo myServo; // myServo 객체 생성
int pos = START_ANGLE; // 현재 각도

// 서보 초기화
void setup() {
  myServo.attach(servoPin, SERVO_MIN_US, SERVO_MAX_US);
  myServo.write(pos);
  Serial.begin(115200);
  Serial.println();
  Serial.println("0~180 각도 입력 (L=0, C=90, R=180, ?=현재 각도)");
}

// 시리얼 한 줄 수신 → 서보 이동
void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim(); // \r, 공백 제거
    rcvString.toUpperCase();
    if (rcvString.length() == 0) return;

    // ===== [시험 수정 구간: 명령 처리] =====
    if (rcvString == "?") {
      Serial.println("현재 각도 : " + String(pos) + " 도");
      return;
    }
    int angle = -1;
    if (rcvString == "L") angle = 0;
    else if (rcvString == "C") angle = 90;
    else if (rcvString == "R") angle = 180;
    else if (isNumber(rcvString)) angle = constrain(rcvString.toInt(), 0, 180);
    // ===== [수정 구간 끝] =====

    if (angle < 0) {
      Serial.println("잘못된 입력: " + rcvString);
      return;
    }
    pos = angle;
    myServo.write(pos); // 지정된 위치로 서보 이동
    Serial.println("서보 각도 : " + String(pos) + " 도");
  }
}

// 문자열이 0~9 숫자로만 이루어졌는지 확인
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}
