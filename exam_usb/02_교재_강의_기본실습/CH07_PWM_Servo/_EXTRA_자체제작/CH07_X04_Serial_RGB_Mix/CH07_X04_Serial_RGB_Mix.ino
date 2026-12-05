/*
 * ==================================================================
 * 코드명   : CH07_X04_Serial_RGB_Mix
 * 분류     : [자체] 보충 — 시리얼 "R,G,B" 입력으로 RGB LED PWM 색 혼합
 * 구현 기능: "255,128,0" 형식(각 0~255, 쉼표 구분, 공백 허용)을 받아 RGB LED 에 PWM 출력
 *            색 이름 명령: RED GREEN BLUE YELLOW CYAN MAGENTA WHITE OFF
 * 장/주차  : 7장 아날로그 출력(PWM) / 7주 (+ 7주차 추가 RGB 랜덤 자료)
 * 출처     : 자체 제작 (CH07_06_RGB_RandomColor 의 analogWriteRange(255)·핀 배치 응용)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3
 * 라이브러리: 없음
 * 핀 연결  : R-220옴-D1(GPIO5), G-220옴-D2(GPIO4), B-220옴-D3(GPIO0), COM-GND
 *            (애노드 공통형이면 COM-3V, COMMON_ANODE=true)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 255,0,0   /   0, 128, 255   /   YELLOW   /   OFF
 * 예상 출력: RGB : 255 0 0
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, COMMON_ANODE
 * 원본 대비: 해당 없음 (자체 제작)
 *            analogWriteRange(255) — 이 스케치는 0~255 범위 (LED 0~1023 과 혼동 주의)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = D1;            // 빨강 (GPIO5)
const int gLedPin = D2;            // 초록 (GPIO4)
const int bLedPin = D3;            // 파랑 (GPIO0)
const bool COMMON_ANODE = false;   // 애노드 공통형이면 true (값 반전)
// ===== [수정 구간 끝] =====

int rValue = 0, gValue = 0, bValue = 0; // 현재 색 값

// PWM 범위·핀 초기화
void setup() {
  Serial.begin(115200);
  Serial.println();
  analogWriteRange(255); // 8비트 0~255
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Write(0, 0, 0);
  Serial.println("R,G,B (각 0~255) 또는 RED/GREEN/BLUE/YELLOW/CYAN/MAGENTA/WHITE/OFF 입력");
}

// 시리얼 한 줄 수신 → 색 출력
void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim(); // \r, 공백 제거
    if (rcvString.length() == 0) return;

    String up = rcvString;
    up.toUpperCase();

    // ===== [시험 수정 구간: 명령 처리] =====
    if (up == "RED") RGBLED_Write(255, 0, 0);
    else if (up == "GREEN") RGBLED_Write(0, 255, 0);
    else if (up == "BLUE") RGBLED_Write(0, 0, 255);
    else if (up == "YELLOW") RGBLED_Write(255, 255, 0);
    else if (up == "CYAN") RGBLED_Write(0, 255, 255);
    else if (up == "MAGENTA") RGBLED_Write(255, 0, 255);
    else if (up == "WHITE") RGBLED_Write(255, 255, 255);
    else if (up == "OFF") RGBLED_Write(0, 0, 0);
    else if (!parseRGB(rcvString)) {
      Serial.println("형식 오류: " + rcvString + "  (예: 255,128,0)");
      return;
    }
    // ===== [수정 구간 끝] =====
  }
}

// "r,g,b" 를 쉼표로 나눠 정수 3개로 변환 후 출력 (성공 true)
bool parseRGB(String s) {
  int c1 = s.indexOf(',');
  int c2 = s.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;

  String rs = s.substring(0, c1);
  String gs = s.substring(c1 + 1, c2);
  String bs = s.substring(c2 + 1);
  rs.trim(); gs.trim(); bs.trim(); // 쉼표 앞뒤 공백 제거
  if (rs.length() == 0 || gs.length() == 0 || bs.length() == 0) return false;

  RGBLED_Write(rs.toInt(), gs.toInt(), bs.toInt());
  return true;
}

// 값 제한(0~255) 후 RGB LED 에 PWM 출력
void RGBLED_Write(int r, int g, int b) {
  rValue = constrain(r, 0, 255);
  gValue = constrain(g, 0, 255);
  bValue = constrain(b, 0, 255);
  if (COMMON_ANODE) {
    analogWrite(rLedPin, 255 - rValue);
    analogWrite(gLedPin, 255 - gValue);
    analogWrite(bLedPin, 255 - bValue);
  } else {
    analogWrite(rLedPin, rValue);
    analogWrite(gLedPin, gValue);
    analogWrite(bLedPin, bValue);
  }
  Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue));
}
