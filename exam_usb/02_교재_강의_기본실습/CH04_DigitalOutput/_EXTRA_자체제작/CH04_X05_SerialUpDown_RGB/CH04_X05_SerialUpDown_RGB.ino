/*
 * ==================================================================
 * 코드명   : CH04_X05_SerialUpDown_RGB
 * 분류     : [자체] 보충 — 과제 4주(2) "Up/Down RGB 순차 표시"의 MQTT 없는 시리얼 버전
 * 구현 기능: "Up" 입력마다 끄기→빨강→초록→파랑→백색→끄기… 한 칸 앞으로,
 *            "Down" 입력마다 한 칸 뒤로(백색←끄기 로 순환). 현재 색 이름을 시리얼에 출력(Text Log 대체)
 * 장/주차  : 4장 디지털 출력 / 4주 (과제 4주(2))
 * 출처     : 자체 제작 (task/4.png 과제 4주(2) 요구사항 + CH04-05 수신 패턴 + RGBLED_Display)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 필수
 * 입력 예시: Up  /  Down  (대소문자 무관, U / D 도 허용)
 * 예상 출력:  입력 명령 :Up
 *            [Up] 색 번호 1 : 빨간색
 * 인터넷   : 불필요 (원 과제는 MQTT — 시험장에서는 이 시리얼판 또는 LoRa 수신 문자열로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 색 이름 배열 / [시험 수정 구간: 명령 처리] → 명령어
 * 원본 대비: 해당 없음(자체 제작). 과제 해석: Up/Down 1회 = 1단계 이동(자동 순환 아님).
 *            MQTT판으로 바꾸려면 callback()에서 payload를 String으로 만들어 stepColor()에 넘기면 됨.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 빨강
const int gLedPin = 4; // D2 초록
const int bLedPin = 0; // D3 파랑
const int COLOR_COUNT = 5; // 끄기, 빨, 초, 파, 백
String colorName[] = {"끄기", "빨간색", "초록색", "파란색", "백색"};
// ===== [수정 구간 끝] =====

String StringPayload = "";  // 수신 문자열
boolean catchFrame = false; // 한 줄 수신 완료 여부
int colorNum = 0;           // 현재 색 번호(0~4)

// 번호에 맞는 색 출력 (0:꺼짐, 1:빨강, 2:초록, 3:파랑, 4:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1: digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4: digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

// 명령에 따라 색 번호를 한 칸 앞/뒤로 (순환)
void stepColor(String cmd) {
  cmd.toUpperCase();
  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "UP" || cmd == "U") {
    colorNum = (colorNum + 1) % COLOR_COUNT;               // 4 다음 0
    Serial.print("[Up] ");
  }
  else if (cmd == "DOWN" || cmd == "D") {
    colorNum = (colorNum - 1 + COLOR_COUNT) % COLOR_COUNT; // 0 이전 4 (음수 방지)
    Serial.print("[Down] ");
  }
  else {
    Serial.println("알 수 없는 명령입니다. Up 또는 Down 입력");
    return;
  }
  // ===== [수정 구간 끝] =====
  RGBLED_Display(colorNum);
  Serial.print("색 번호 ");
  Serial.print(colorNum);
  Serial.print(" : ");
  Serial.println(colorName[colorNum]);
}

// 핀 설정, 끄기 상태로 시작
void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  Serial.begin(115200);
  Serial.println();
  Serial.println("Up / Down 을 입력하세요 (줄 끝 '새 줄'). 현재: 끄기");
}

// '\n'까지 한 줄 받아 stepColor() 실행
void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n') StringPayload += ch;
    else catchFrame = true;
  }

  if (catchFrame) {
    StringPayload.trim();
    if (StringPayload.length() > 0) {
      Serial.println(" 입력 명령 :" + StringPayload);
      stepColor(StringPayload);
    }
    catchFrame = false;
    StringPayload = "";
  }
}
