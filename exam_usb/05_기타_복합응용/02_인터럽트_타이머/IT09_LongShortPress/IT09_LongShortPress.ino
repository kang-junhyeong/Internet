/*
 * ==================================================================
 * 코드명   : IT09_LongShortPress
 * 분류     : [자체] 복합 응용 (교재 8장 인터럽트 CHANGE + 디바운스 + 시간 측정)
 * 구현 기능: 버튼을 짧게 누름 / 길게 누름 구분
 *            짧게(LONG_MS 미만) 눌렀다 떼면 → 외부 LED 토글
 *            길게(LONG_MS 이상) 누르고 있으면 → 떼기 전에 바로 RGB 다음 색 (OFF→R→G→B)
 *            ISR(CHANGE)은 "변화 있음" 플래그와 시간만 기록, 디바운스·판정은 loop 에서
 *            (DEBOUNCE_MS 동안 변화가 없을 때 핀을 읽어 안정된 상태로 인정)
 * 장/주차  : 8장 하드웨어 인터럽트 / 복합
 * 출처     : 자체 제작 (참고: CH08_02_DoorInterrupt(CHANGE + 플래그 + 50ms 무시), CH05_03_Touch_RGB_SerialEdge)
 * 준비 부품: NodeMCU 1, 터치센서 1 (또는 푸시버튼), LED 1, RGB LED(캐소드 공통) 1, 220Ω 4
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품          | 부품 핀    | NodeMCU                     |
 *   |---------------|------------|-----------------------------|
 *   | 터치센서      | SIG        | D4 (GPIO2)                  |
 *   | (푸시버튼)    | 양쪽       | D4 / GND (PRESSED LOW 그대로)  |
 *   | LED           | + / -      | D5 (GPIO14) -220Ω / GND     |
 *   | RGB LED       | R / G / B  | D1 / D2 / D3 (각 220Ω), 공통 GND |
 * 시리얼   : 115200 bps
 * 입력 예시: (짧게 터치)  /  (1초 이상 터치 유지)
 * 예상 출력: 짧게 누름 (180 ms) → LED ON
 *            길게 누름 (1000 ms 이상) → RGB : RED
 *            (길게 누른 뒤 뗌: 1530 ms)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LONG_MS(길게 기준), DEBOUNCE_MS, 핀, PRESSED
 * 원본 대비: 해당 없음(자체 제작)
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int buttonPin = 2;     // D4 터치센서/버튼
#define PRESSED LOW          // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const int ledPin = 14;       // D5 LED (짧게 누름)
const int rLedPin = 5;       // D1 RGB 빨강 (길게 누름)
const int gLedPin = 4;       // D2 RGB 초록
const int bLedPin = 0;       // D3 RGB 파랑
const unsigned long LONG_MS = 1000;    // 이 시간 이상 누르면 길게 누름
const unsigned long DEBOUNCE_MS = 30;  // 채터링 안정 대기 시간
// ===== [수정 구간 끝] =====

volatile boolean edgeFlag = false;       // ISR: 핀 변화 있음
volatile unsigned long lastEdgeTime = 0; // ISR: 마지막 변화 시간

boolean stableState = !PRESSED;          // 디바운스된 버튼 상태
unsigned long pressStart = 0;            // 누르기 시작한 시간
boolean longHandled = false;             // 이번 누름에서 길게 처리를 했는지
boolean ledState = false;
int colorSelect = 0;                     // 0:OFF 1:R 2:G 3:B
String colorName[4] = {"OFF", "RED", "GREEN", "BLUE"};

// 버튼 ISR (CHANGE): 변화 시간만 기록
void IRAM_ATTR buttonISR() {
  lastEdgeTime = millis();
  edgeFlag = true;
}

// 번호에 따라 RGB 출력
void RGBLED_Display(int Num) {
  digitalWrite(rLedPin, Num == 1 ? HIGH : LOW);
  digitalWrite(gLedPin, Num == 2 ? HIGH : LOW);
  digitalWrite(bLedPin, Num == 3 ? HIGH : LOW);
}

// 짧게 누름 동작
void shortPressAction(unsigned long duration) {
  ledState = !ledState;
  digitalWrite(ledPin, ledState);
  Serial.println("짧게 누름 (" + String(duration) + " ms) → LED " + String(ledState ? "ON" : "OFF"));
}

// 길게 누름 동작
void longPressAction() {
  colorSelect = (colorSelect + 1) % 4;
  RGBLED_Display(colorSelect);
  Serial.println("길게 누름 (" + String(LONG_MS) + " ms 이상) → RGB : " + colorName[colorSelect]);
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  RGBLED_Display(0);
  if (PRESSED == LOW) pinMode(buttonPin, INPUT_PULLUP);
  else pinMode(buttonPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, CHANGE); // 누름·뗌 모두
  Serial.println();
  Serial.println("===== 짧게 누름(LED) / 길게 누름(RGB, " + String(LONG_MS) + " ms) =====");
}

void loop() {
  // 1) 디바운스: 마지막 변화 후 DEBOUNCE_MS 동안 조용하면 핀 상태 확정
  if (edgeFlag && millis() - lastEdgeTime >= DEBOUNCE_MS) {
    edgeFlag = false;
    boolean reading = digitalRead(buttonPin);
    if (reading != stableState) {
      stableState = reading;
      if (stableState == PRESSED) {            // 눌림 확정
        pressStart = millis() - DEBOUNCE_MS;   // 실제 누른 시점 근사
        longHandled = false;
      } else {                                 // 뗌 확정
        unsigned long duration = millis() - DEBOUNCE_MS - pressStart;
        if (longHandled) Serial.println("  (길게 누른 뒤 뗌: " + String(duration) + " ms)");
        else shortPressAction(duration);
      }
    }
  }

  // 2) 누르고 있는 동안 LONG_MS 가 지나면 바로 길게 누름 처리 (한 번만)
  if (stableState == PRESSED && !longHandled && millis() - pressStart >= LONG_MS) {
    longHandled = true;
    longPressAction();
  }
}
