/*
 * ==================================================================
 * 코드명   : CH05_X01_Button_Debounce
 * 분류     : [자체] 보충 — 푸시버튼/자석스위치 INPUT_PULLUP + millis 디바운스
 * 구현 기능: 버튼(또는 자석스위치)을 내부 풀업으로 읽고, 50ms 동안 값이 안정될 때만 상태 변화로 인정.
 *            눌림(LOW)마다 외부 LED 토글. 자석스위치 모드면 열림/닫힘 문구로 출력
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 자체 제작 (교재 p.145 내부 풀업 pinMode(2, INPUT_PULLUP), 실험 5-1 회로 응용)
 * 준비 부품: NodeMCU 1, 푸시버튼(택트스위치) 또는 자석스위치 1, LED 1, 220Ω 1 (풀업 저항 불필요)
 * 라이브러리: 없음
 * 핀 연결  : 버튼/스위치 한쪽 - D4(GPIO2), 다른 쪽 - GND (내부 풀업이라 저항 없음)
 *            LED: D5(GPIO14) - 220Ω - LED - GND
 *            ※ D4는 온보드 LED와 같은 핀 → 누르는 동안 온보드 LED도 켜짐(정상).
 *            ※ D4는 부팅 시 HIGH 필요 → 버튼을 누른 채/자석을 붙인 채 리셋하지 말 것. 문제 시 BUTTON_PIN을 12(D6)로.
 * 시리얼   : 115200 bps
 * 입력 예시: 버튼 누르기/떼기
 * 예상 출력: 버튼 눌림 → LED ON (누적 1회)  /  버튼 떼어짐
 *            (MAGNET_MODE=true) 문 닫힘(자석 붙음)  /  문 열림(자석 떨어짐)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 디바운스 시간, 자석스위치 모드
 * 원본 대비: 해당 없음(자체 제작). 원문(실험 5-1/5-2)에는 디바운스 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int BUTTON_PIN = 2;               // D4(GPIO2). 부팅 문제 시 12(D6)
const int ledPin = 14;                  // D5(GPIO14) 외부 LED
const unsigned long DEBOUNCE_MS = 50;   // 디바운스 시간(ms)
const bool MAGNET_MODE = false;         // true: 자석스위치 문구(열림/닫힘), LED는 열림일 때 켜짐
// ===== [수정 구간 끝] =====

int stableState = HIGH;          // 디바운스 후 확정 상태 (풀업이라 평소 HIGH)
int lastReading = HIGH;          // 직전에 읽은 값(흔들림 포함)
unsigned long lastChangeTime = 0;// 값이 마지막으로 바뀐 시각
bool ledState = false;           // LED 상태
int pressCount = 0;              // 눌림 횟수

// 핀 설정
void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP); // 내부 풀업: 안 누름=HIGH, 누름=LOW
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.begin(115200);
  Serial.println();
  Serial.println(MAGNET_MODE ? "자석스위치 디바운스 데모" : "푸시버튼 디바운스 데모");
}

// 확정된 상태 변화 처리
void onStateChanged(int state) {
  if (MAGNET_MODE) {
    if (state == LOW) { digitalWrite(ledPin, LOW);  Serial.println("문 닫힘(자석 붙음)"); }
    else              { digitalWrite(ledPin, HIGH); Serial.println("문 열림(자석 떨어짐)"); }
    return;
  }
  if (state == LOW) {              // 눌림 순간(하강 에지)
    pressCount++;
    ledState = !ledState;
    digitalWrite(ledPin, ledState ? HIGH : LOW);
    Serial.print("버튼 눌림 → LED ");
    Serial.print(ledState ? "ON" : "OFF");
    Serial.print(" (누적 ");
    Serial.print(pressCount);
    Serial.println("회)");
  } else {                         // 떼어짐 순간(상승 에지)
    Serial.println("버튼 떼어짐");
  }
}

// 읽은 값이 DEBOUNCE_MS 동안 그대로면 확정
void loop() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {    // 값이 흔들리면 타이머 다시 시작
    lastChangeTime = millis();
    lastReading = reading;
  }

  if (millis() - lastChangeTime >= DEBOUNCE_MS && reading != stableState) {
    stableState = reading;         // 안정된 새 상태로 확정
    onStateChanged(stableState);
  }
}
