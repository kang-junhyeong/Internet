/*
 * ==================================================================
 * 코드명   : CH08_X01_ButtonToggleDebounce
 * 분류     : [자체] 보충 — 수업 자료에 디바운스 코드가 없어 직접 작성 (ISR 플래그 + loop millis 디바운스)
 * 구현 기능: 버튼(또는 터치)을 누를 때마다 LED ON/OFF 토글. ISR은 플래그만 세우고,
 *            loop에서 millis()로 DEBOUNCE_MS 안의 중복 입력(채터링)을 무시
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 작성 (참고: 교재 실험 8-4 터치 FALLING, 실험 8-5 ISR 플래그 구조)
 * 준비 부품: NodeMCU 1, 푸시버튼(또는 터치스위치) 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : 버튼 한쪽-D4(GPIO2), 다른 쪽-GND (내부 풀업 → 누르면 LOW → FALLING)
 *            터치스위치(IM120710023)면 S-D4, V-3V, G-GND (터치하면 LOW)
 *            LED: D5(GPIO14)-220Ω-LED-GND
 *            ※D4는 부팅 스트래핑 핀 — 버튼을 누른 채로 전원/리셋하지 말 것
 * 시리얼   : 115200 bps
 * 입력 예시: (버튼을 한 번 누름)
 * 예상 출력: [1] LED ON   /   [2] LED OFF   (무시된 채터링 수: 3)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 디바운스 시간, 모드
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int buttonPin = 2;               // D4(GPIO2) 버튼/터치 입력
const int ledPin    = 14;              // D5(GPIO14) LED
const unsigned long DEBOUNCE_MS = 200; // 이 시간 안의 재입력은 무시(ms)
#define BUTTON_MODE FALLING            // 누를 때 LOW가 되면 FALLING, HIGH가 되면 RISING
// ===== [수정 구간 끝] =====

volatile boolean buttonFlag = false;      // ISR → loop 플래그
volatile unsigned long isrCount = 0;      // ISR 호출 총 횟수(채터링 포함)

boolean ledState = LOW;                   // 현재 LED 상태
unsigned long lastPressTime = 0;          // 마지막으로 인정한 입력 시각
unsigned long acceptCount = 0;            // 인정된 입력 횟수

// ISR: 플래그만 세움 (짧게, Serial/delay 금지)
void IRAM_ATTR buttonISR() {
  buttonFlag = true;
  isrCount++;
}

void setup() {
  Serial.begin(115200);                 // 통신속도 설정
  pinMode(buttonPin, INPUT_PULLUP);     // 내부 풀업 (터치모듈이면 영향 없음)
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, ledState);
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, BUTTON_MODE);
  Serial.println("버튼을 누르면 LED가 토글됩니다.");
}

void loop() {
  if (buttonFlag) {
    buttonFlag = false;                           // 플래그 먼저 지움
    if (millis() - lastPressTime >= DEBOUNCE_MS) { // 디바운스 시간 지났으면 인정
      lastPressTime = millis();
      ledState = !ledState;                       // LED 토글
      digitalWrite(ledPin, ledState);
      acceptCount++;

      noInterrupts();                             // ISR 변수 안전하게 복사
      unsigned long total = isrCount;
      interrupts();

      Serial.print("[");
      Serial.print(acceptCount);
      Serial.print("] LED ");
      Serial.print(ledState ? "ON" : "OFF");
      Serial.print("   (무시된 채터링 수: ");
      Serial.print(total - acceptCount);
      Serial.println(")");
    }
    // 디바운스 시간 안의 입력은 그냥 버림(채터링)
  }
  // 여기서 다른 작업 가능
}
