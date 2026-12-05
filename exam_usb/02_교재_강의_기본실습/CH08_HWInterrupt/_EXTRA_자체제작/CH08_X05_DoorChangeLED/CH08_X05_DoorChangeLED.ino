/*
 * ==================================================================
 * 코드명   : CH08_X05_DoorChangeLED
 * 분류     : [자체] 응용 — 자석스위치 CHANGE 인터럽트로 문 열림/닫힘 감지 (강의 p.4~5 개념 완성판)
 * 구현 기능: 문이 열리면(HIGH) "Door is open !!!" + LED 켜기 + 열림 횟수 증가,
 *            닫히면(LOW) "Door is closed !!!" + LED 끄기 + 열려 있던 시간(초) 출력.
 *            열린 채로 ALARM_SEC 이상 지나면 경고 1회 출력. 채터링은 loop에서 millis로 무시
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 작성 (참고: 강의 [9주] p.4~5, 교재 p.212~213 자석스위치 회로)
 * 준비 부품: NodeMCU 1, 자석스위치(리드스위치) 1, 220Ω 2, LED 1
 * 라이브러리: 없음
 * 핀 연결  : 3V-220Ω-D5(GPIO14)-자석스위치-GND (220Ω 풀업 + 내부 풀업)
 *            LED: D6(GPIO12)-220Ω-LED-GND  (D5는 자석스위치가 사용 → 표준 LED핀 D5 대신 D6)
 * 시리얼   : 115200 bps
 * 입력 예시: (자석을 뗌 → 다시 붙임)
 * 예상 출력: Door is open !!! (열림 횟수: 1)  →  Door is closed !!! (열려 있던 시간: 3.2초)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 디바운스, 경고 시간
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int doorPin = 14;                 // D5(GPIO14) 자석스위치
const int ledPin  = 12;                 // D6(GPIO12) LED
const unsigned long DEBOUNCE_MS = 50;   // 채터링 무시(ms)
const unsigned long ALARM_SEC = 10;     // 열림 경고 시간(초)
// ===== [수정 구간 끝] =====

volatile boolean doorChanged = false;   // ISR → loop 플래그

boolean doorOpen = false;               // 현재 확정된 문 상태
unsigned long lastChangeTime = 0;       // 마지막 처리 시각
unsigned long openStartTime = 0;        // 열린 시각
unsigned long openCount = 0;            // 열림 횟수
boolean alarmPrinted = false;           // 경고 출력 여부

// ISR: 상태 변화 플래그만
void IRAM_ATTR doorChange() {
  doorChanged = true;
}

// 현재 핀 값을 읽어 상태가 바뀌었으면 처리
void checkDoor() {
  boolean nowOpen = digitalRead(doorPin);   // HIGH=떨어짐=열림, LOW=붙음=닫힘
  if (nowOpen == doorOpen) return;          // 채터링 후 원래 상태로 돌아온 경우
  doorOpen = nowOpen;

  if (doorOpen) {
    openCount++;
    openStartTime = millis();
    alarmPrinted = false;
    digitalWrite(ledPin, HIGH);
    Serial.print("Door is open !!! (열림 횟수: ");
    Serial.print(openCount);
    Serial.println(")");
  } else {
    digitalWrite(ledPin, LOW);
    Serial.print("Door is closed !!! (열려 있던 시간: ");
    Serial.print((millis() - openStartTime) / 1000.0, 1);
    Serial.println("초)");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(doorPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  doorOpen = digitalRead(doorPin);          // 시작 상태
  digitalWrite(ledPin, doorOpen);
  if (doorOpen) openStartTime = millis();
  Serial.println(doorOpen ? "시작 상태: 열림" : "시작 상태: 닫힘");
  attachInterrupt(digitalPinToInterrupt(doorPin), doorChange, CHANGE); // 열림·닫힘 모두
}

void loop() {
  // 1) 변화 처리 (마지막 변화 후 DEBOUNCE_MS 지나서 확정)
  if (doorChanged && millis() - lastChangeTime >= DEBOUNCE_MS) {
    doorChanged = false;
    lastChangeTime = millis();
    checkDoor();
  }

  // 2) 오래 열려 있으면 경고 1회
  if (doorOpen && !alarmPrinted && millis() - openStartTime >= ALARM_SEC * 1000UL) {
    Serial.print("[경고] 문이 ");
    Serial.print(ALARM_SEC);
    Serial.println("초 이상 열려 있습니다!");
    alarmPrinted = true;
  }
}
