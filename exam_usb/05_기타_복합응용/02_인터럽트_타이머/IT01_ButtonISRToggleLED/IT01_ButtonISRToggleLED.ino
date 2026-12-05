/*
 * ==================================================================
 * 코드명   : IT01_ButtonISRToggleLED
 * 분류     : [자체] 복합 응용 (교재 8장 외부 인터럽트 — 플래그 패턴)
 * 구현 기능: 버튼(터치센서)을 누르면 하드웨어 인터럽트(ISR) 발생 → LED 토글(ON↔OFF)
 *            ISR 안에서는 시간 비교(디바운스) + 플래그만 세움, LED 변경·Serial 출력은 loop 에서
 *            누른 횟수와 LED 상태를 시리얼에 출력
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 제작 (참고: CH08_02_DoorInterrupt(플래그), CH08_04_PIRExtINT(attachInterrupt))
 * 준비 부품: NodeMCU 1, 터치센서 1 (또는 푸시버튼 1), LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품          | 부품 핀 | NodeMCU                 |
 *   |---------------|---------|-------------------------|
 *   | 터치센서      | SIG     | D4 (GPIO2)              |
 *   | (푸시버튼)    | 양쪽    | D4 / GND (PRESSED LOW 그대로) |
 *   | LED           | + / -   | D5 (GPIO14) -220Ω / GND |
 * 시리얼   : 115200 bps
 * 입력 예시: (버튼 누름)
 * 예상 출력: 버튼 1회 → LED ON
 *            버튼 2회 → LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PRESSED, DEBOUNCE_MS
 * 원본 대비: 해당 없음(자체 제작). ISR = IRAM_ATTR + volatile, ISR 안 Serial/delay 없음
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int buttonPin = 2;     // D4 터치센서/버튼
#define PRESSED LOW          // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const int ledPin = 14;       // D5 LED
const unsigned long DEBOUNCE_MS = 200; // 이 시간 안의 재인터럽트는 무시(채터링)
// ===== [수정 구간 끝] =====

volatile boolean buttonFlag = false;      // ISR → loop 알림
volatile unsigned long lastISRTime = 0;   // 마지막으로 인정한 인터럽트 시간
boolean ledState = false;                 // LED 상태
int pressCount = 0;                       // 누른 횟수

// 버튼 ISR: 디바운스 후 플래그만 세움
void IRAM_ATTR buttonISR() {
  unsigned long now = millis();
  if (now - lastISRTime > DEBOUNCE_MS) {  // 채터링 무시
    lastISRTime = now;
    buttonFlag = true;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  if (PRESSED == LOW) pinMode(buttonPin, INPUT_PULLUP);
  else pinMode(buttonPin, INPUT);
  // 누르는 순간의 에지에서 인터럽트 (HIGH 논리 → RISING, LOW 논리 → FALLING)
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, (PRESSED == HIGH) ? RISING : FALLING);
  Serial.println();
  Serial.println("===== 버튼 인터럽트 → LED 토글 =====");
}

void loop() {
  if (buttonFlag) {          // ISR 이 플래그를 세웠으면
    buttonFlag = false;      // 플래그 지우기
    pressCount++;
    ledState = !ledState;    // 토글
    digitalWrite(ledPin, ledState);
    Serial.println("버튼 " + String(pressCount) + "회 → LED " + String(ledState ? "ON" : "OFF"));
  }
  // 여기서 다른 작업을 해도 버튼 입력을 놓치지 않음 (인터럽트의 장점)
}
