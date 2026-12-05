/*
 * ==================================================================
 * 코드명   : CH09_09_DelayVsMillis
 * 분류     : [수업] 강의 p.5 / 교재 그림 9.2 p.235 개념 조각 기반 (실행 데모로 보완)
 * 구현 기능: delay() 방식과 millis() 방식 LED 깜박임 비교.
 *            시리얼 "D" = delay 방식(차단 — 깜박이는 동안 버튼/시리얼 반응 느림),
 *            "M" = millis 방식(비차단 — 깜박이면서 동시에 버튼 즉시 반응)
 *            버튼을 누르면 "버튼 눌림" 출력 → 두 방식의 반응 속도 차이 확인
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 강의 [10주] p.5, 교재 p.235 그림 9.2, original_code/CH09/CH09-09_DelayVsMillis_lec.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1, 버튼 1 (버튼 없어도 시리얼로 확인 가능)
 * 라이브러리: 없음
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND / 버튼: D6(GPIO12)-버튼-GND (내부 풀업)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: D  /  M
 * 예상 출력: [모드] delay 방식 (차단)  /  [모드] millis 방식 (비차단)  /  버튼 눌림 (12034 ms)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, BLINK_MS
 * 원본 대비: 원문은 loop 조각 2개((a) delay(2000), (b) if(millis()-time>2000){time=millis(); ...})뿐.
 *            원문 변수 time은 코어 함수명과 겹칠 수 있어 lastTime으로 바꿈. ledPin 선언·setup 추가,
 *            (a)는 LED를 켜기만 하던 것을 켜기/끄기 반복으로 보완
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14;        // D5(GPIO14) LED
const int buttonPin = 12;     // D6(GPIO12) 버튼
const unsigned long BLINK_MS = 2000; // 깜박임 간격(ms) — 원문 2000(교재 1000)
// ===== [수정 구간 끝] =====

boolean useMillis = true;     // true: millis 방식, false: delay 방식
unsigned long lastTime = 0;   // 이전 시간 (원문의 time)
boolean ledState = LOW;
boolean lastButton = HIGH;

// 시리얼 명령 확인 (D / M)
void checkSerial() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "D") { useMillis = false; Serial.println("[모드] delay 방식 (차단)"); }
    else if (cmd == "M") { useMillis = true; Serial.println("[모드] millis 방식 (비차단)"); }
  }
}

// 버튼 눌림 확인 (폴링, 에지 검출)
void checkButton() {
  boolean nowButton = digitalRead(buttonPin);
  if (lastButton == HIGH && nowButton == LOW) {
    Serial.print("버튼 눌림 (");
    Serial.print(millis());
    Serial.println(" ms)");
  }
  lastButton = nowButton;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.println("명령: D=delay 방식, M=millis 방식");
  Serial.println("[모드] millis 방식 (비차단)");
}

void loop() {
  checkSerial();
  checkButton();

  if (!useMillis) {
    // (a) delay() 사용 — 차단 함수: 정해진 시간 동안 다른 작업을 할 수 없음
    digitalWrite(ledPin, HIGH);
    delay(BLINK_MS); // 2초 동안 정지 (이동안 버튼 무시됨)
    digitalWrite(ledPin, LOW);
    delay(BLINK_MS);
  }
  else {
    // (b) [타이머 이용] millis() — 시작 후 경과 시간(ms) 반환, 기다리지 않음
    if (millis() - lastTime > BLINK_MS) { // 이전시간과의 차가 2초 이상이면
      lastTime = millis();                // 현재시간을 이전시간에 저장
      ledState = !ledState;
      digitalWrite(ledPin, ledState);
    }
  }
}
