/*
 * ==================================================================
 * 코드명   : CH04_X03_RGBSequence_Millis
 * 분류     : [자체] 보충 — CH04-04 RGB 순차 제어를 millis()로 바꾼 비차단판
 * 구현 기능: RGB LED를 1초마다 끄기→빨강→초록→파랑→백색 순으로 반복(delay 없음).
 *            동시에 온보드 LED를 0.25초마다 깜박이고, 시리얼 'P'로 일시정지/재개 → loop가 막히지 않음을 확인
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 자체 제작 (CH04-04 RGBLED_Display + CH04-02 millis 패턴 결합)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND / 온보드 LED D4(내장)
 * 시리얼   : 115200 bps
 * 입력 예시: P   (일시정지/재개 토글, 대소문자 무관)
 * 예상 출력: LED 끄기 / 빨간색 LED ON / 초록색 LED ON / 파란색 LED ON / 백색 LED ON ... / 일시정지 / 재개
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 색 간격, 깜박임 간격
 * 원본 대비: 해당 없음(자체 제작). RGBLED_Display()는 CH04-04 교재판과 동일.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 빨강
const int gLedPin = 4; // D2 초록
const int bLedPin = 0; // D3 파랑
const unsigned long COLOR_INTERVAL = 1000; // 색 바뀌는 간격(ms)
const unsigned long BLINK_INTERVAL = 250;  // 온보드 LED 깜박임 간격(ms)
const int COLOR_COUNT = 5;                 // 0~4
// ===== [수정 구간 끝] =====

unsigned long lastColorTime = 0; // 이전 색 변경 시각
unsigned long lastBlinkTime = 0; // 이전 깜박임 시각
int colorNum = 0;                // 현재 색 번호
bool paused = false;             // 일시정지 여부
bool blinkState = HIGH;          // 온보드 LED 상태(HIGH=꺼짐)

// 번호에 맞는 색 출력 (0:꺼짐, 1:빨강, 2:초록, 3:파랑, 4:백색)
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
    break;
    case 1 :
      digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
    break;
    case 2 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
    break;
    case 3 :
      digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
    break;
    case 4 :
      digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
    break;
  }
}

// 핀 설정, 첫 색(끄기) 표시
void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, blinkState);
  Serial.begin(115200);
  Serial.println();
  Serial.println("RGB 순차 제어 (millis). P = 일시정지/재개");
  RGBLED_Display(colorNum);
  lastColorTime = millis();
}

// 세 가지 일을 동시에: 시리얼 확인, 색 변경, 온보드 LED 깜박임
void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'P' || ch == 'p') {
      paused = !paused;
      Serial.println(paused ? "일시정지" : "재개");
    }
  }

  // 2) 1초마다 다음 색
  if (!paused && millis() - lastColorTime >= COLOR_INTERVAL) {
    lastColorTime = millis();
    colorNum = (colorNum + 1) % COLOR_COUNT; // 4 다음 0
    RGBLED_Display(colorNum);
  }

  // 3) 온보드 LED 깜박임 (색 변경과 독립적으로 계속 동작)
  if (millis() - lastBlinkTime >= BLINK_INTERVAL) {
    lastBlinkTime = millis();
    blinkState = !blinkState;
    digitalWrite(LED_BUILTIN, blinkState);
  }
}
