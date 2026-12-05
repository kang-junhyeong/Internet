/*
 * ==================================================================
 * 코드명   : CH04_X04_SerialRGBCommand
 * 분류     : [자체] 보충 — 시리얼 문자 명령(R/G/B/W/OFF)으로 RGB LED 제어
 * 구현 기능: 한 줄 명령을 받아 RGB 색 설정. R=빨강, G=초록, B=파랑, W=백색, OFF=끄기
 *            (추가: Y=노랑, C=청록, M=진분홍). 대소문자 무관, 잘못된 명령은 안내 출력
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 자체 제작 (CH04-03/CH04-05의 StringPayload·catchFrame 수신 패턴 응용, MQTT CH04-07 대체용)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 필수 (Both NL & CR도 가능)
 * 입력 예시: R  /  g  /  W  /  OFF  /  Y
 * 예상 출력:  입력 명령 :R
 *            빨간색 LED ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 / [시험 수정 구간: 명령 처리] → 명령 문자열·색
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 빨강
const int gLedPin = 4; // D2 초록
const int bLedPin = 0; // D3 파랑
// ===== [수정 구간 끝] =====

String StringPayload = "";  // 수신 문자열
boolean catchFrame = false; // 한 줄 수신 완료 여부

// R, G, B 각각 켜기(true)/끄기(false) — 캐소드 공통형 정논리
void setRGB(bool r, bool g, bool b) {
  digitalWrite(rLedPin, r ? HIGH : LOW);
  digitalWrite(gLedPin, g ? HIGH : LOW);
  digitalWrite(bLedPin, b ? HIGH : LOW);
}

// 명령 문자열을 해석해 색 출력
void RGBCommand(String cmd) {
  cmd.toUpperCase(); // 대소문자 무관
  // ===== [시험 수정 구간: 명령 처리] =====
  if      (cmd == "R")   { setRGB(true,  false, false); Serial.println("빨간색 LED ON"); }
  else if (cmd == "G")   { setRGB(false, true,  false); Serial.println("초록색 LED ON"); }
  else if (cmd == "B")   { setRGB(false, false, true ); Serial.println("파란색 LED ON"); }
  else if (cmd == "W")   { setRGB(true,  true,  true ); Serial.println("백색 LED ON"); }
  else if (cmd == "Y")   { setRGB(true,  true,  false); Serial.println("노란색 LED ON"); }
  else if (cmd == "C")   { setRGB(false, true,  true ); Serial.println("청록색 LED ON"); }
  else if (cmd == "M")   { setRGB(true,  false, true ); Serial.println("진분홍색 LED ON"); }
  else if (cmd == "OFF") { setRGB(false, false, false); Serial.println("LED 끄기"); }
  else {
    Serial.println("알 수 없는 명령입니다. R / G / B / W / Y / C / M / OFF 중 입력");
  }
  // ===== [수정 구간 끝] =====
}

// 핀 설정, 안내 출력
void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  setRGB(false, false, false);
  Serial.begin(115200);
  Serial.println();
  Serial.println("명령: R / G / B / W / OFF (추가 Y / C / M) — 줄 끝 '새 줄'");
}

// '\n'까지 한 줄 받아 명령 실행
void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n') StringPayload += ch;
    else catchFrame = true;
  }

  if (catchFrame) {
    StringPayload.trim(); // '\r'·공백 제거
    if (StringPayload.length() > 0) {
      Serial.println(" 입력 명령 :" + StringPayload);
      RGBCommand(StringPayload);
    }
    catchFrame = false;
    StringPayload = "";
  }
}
