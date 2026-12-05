/*
 * ==================================================================
 * 코드명   : CH08_X04_ModeChange
 * 분류     : [자체] 응용 — 인터럽트로 동작 모드(0~3) 변경 (실험 8-4 순환 구조 + 디바운스)
 * 구현 기능: 터치/버튼 FALLING 인터럽트마다 mode 0→1→2→3→0 순환 (loop에서 millis 디바운스)
 *            mode 0: LED 끄기 / 1: LED 켜기 / 2: 1초 깜박임 / 3: 0.2초 빠른 깜박임
 *            깜박임은 delay 없이 millis()로 처리 → 깜박이는 중에도 입력에 즉시 반응
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 작성 (참고: 교재 실험 8-4 touchInputNum 0~3 순환)
 * 준비 부품: NodeMCU 1, 터치스위치(IM120710023) 또는 버튼 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V, G-GND (버튼이면 D4-버튼-GND) / LED: D5(GPIO14)-220Ω-LED-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (터치 1회)
 * 예상 출력: MODE 2 : 1초 깜박임
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 모드 수, 깜박임 주기 / [시험 수정 구간: 모드 동작]
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2;          // D4(GPIO2)
const int ledPin = 14;                 // D5(GPIO14)
const int MODE_NUM = 4;                // 모드 개수 (0 ~ MODE_NUM-1)
const unsigned long DEBOUNCE_MS = 250; // 디바운스(ms)
const unsigned long SLOW_MS = 1000;    // mode 2 깜박임 주기
const unsigned long FAST_MS = 200;     // mode 3 깜박임 주기
// ===== [수정 구간 끝] =====

volatile boolean touchFlag = false;    // ISR → loop 플래그
int mode = 0;                          // 현재 모드
unsigned long lastTouchTime = 0;       // 마지막 인정 입력 시각
unsigned long lastBlinkTime = 0;       // 마지막 깜박임 시각
boolean ledState = LOW;

// ISR: 플래그만
void IRAM_ATTR touchOccur() {
  touchFlag = true;
}

// 모드 이름 출력
void printMode() {
  Serial.print("MODE ");
  Serial.print(mode);
  if (mode == 0) Serial.println(" : LED 끄기");
  else if (mode == 1) Serial.println(" : LED 켜기");
  else if (mode == 2) Serial.println(" : 1초 깜박임");
  else if (mode == 3) Serial.println(" : 0.2초 빠른 깜박임");
  else Serial.println();
}

// 주기 interval마다 LED 반전 (delay 없이)
void blinkLED(unsigned long interval) {
  if (millis() - lastBlinkTime >= interval) {
    lastBlinkTime = millis();
    ledState = !ledState;
    digitalWrite(ledPin, ledState);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, FALLING);
  printMode();
}

void loop() {
  // 1) 입력 처리 (디바운스)
  if (touchFlag) {
    touchFlag = false;
    if (millis() - lastTouchTime >= DEBOUNCE_MS) {
      lastTouchTime = millis();
      mode++;
      if (mode >= MODE_NUM) mode = 0;  // 순환
      printMode();
    }
  }

  // ===== [시험 수정 구간: 모드 동작] =====
  switch (mode) {
    case 0: ledState = LOW;  digitalWrite(ledPin, LOW);  break;
    case 1: ledState = HIGH; digitalWrite(ledPin, HIGH); break;
    case 2: blinkLED(SLOW_MS); break;
    case 3: blinkLED(FAST_MS); break;
  }
  // ===== [모드 동작 끝] =====
}
