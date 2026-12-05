/*
 * ==================================================================
 * 코드명   : CH05_X02_EdgeCounter
 * 분류     : [자체] 보충 — 상태 변화(에지) 검출 카운터
 * 구현 기능: last/current 비교로 하강·상승 에지를 검출해 횟수를 셈.
 *            시리얼 F=하강만, R=상승만, C=양쪽(change) 세기 선택, 0=카운트 초기화, ?=현재 상태 출력
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 자체 제작 (CH05-02/03/04의 lastTouch·currentTouch 에지 검출 패턴 정리)
 * 준비 부품: NodeMCU 1, 터치센서/푸시버튼/PIR 중 1
 * 라이브러리: 없음
 * 핀 연결  : 센서 출력(또는 버튼 한쪽) - D4(GPIO2) / 버튼이면 다른 쪽 GND + USE_PULLUP=true
 *            터치센서 S-D4, V-3V3, G-GND (USE_PULLUP=false 가능)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (F/R/C/0/? 외 문자는 무시)
 * 입력 예시: F  /  R  /  C  /  0  /  ?
 * 예상 출력: 하강 에지 (HIGH→LOW) → 카운트 3
 *            상승 에지 (LOW→HIGH)          (세지 않는 에지는 표시만)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 풀업, 기본 모드, 디바운스 시간
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int inputPin = 2;               // D4(GPIO2)
const bool USE_PULLUP = true;         // 버튼이면 true, 센서 출력이면 false도 가능
char countMode = 'F';                 // 'F'=하강, 'R'=상승, 'C'=양쪽
const unsigned long DEBOUNCE_MS = 30; // 에지 후 무시 시간(채터링 방지, PIR은 0이어도 됨)
// ===== [수정 구간 끝] =====

boolean lastState = HIGH;    // 이전 상태
boolean currentState = HIGH; // 현재 상태
int edgeCount = 0;           // 센 횟수
unsigned long lastEdgeTime = 0; // 마지막 에지 시각

// 현재 모드 이름 출력
void printMode() {
  Serial.print("세기 모드: ");
  if (countMode == 'F') Serial.println("하강 에지(F)");
  if (countMode == 'R') Serial.println("상승 에지(R)");
  if (countMode == 'C') Serial.println("양쪽 에지(C)");
}

// 핀 설정, 초기 상태 읽기
void setup() {
  pinMode(inputPin, USE_PULLUP ? INPUT_PULLUP : INPUT);
  Serial.begin(115200);
  lastState = digitalRead(inputPin); // 시작 상태를 기준으로 (가짜 에지 방지)
  Serial.println();
  Serial.println("에지 카운터: F=하강, R=상승, C=양쪽, 0=초기화, ?=상태");
  printMode();
}

// 시리얼 명령 처리 + 에지 검출
void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'f' || ch == 'r' || ch == 'c') ch = ch - 'a' + 'A'; // 소문자 허용
    if (ch == 'F' || ch == 'R' || ch == 'C') { countMode = ch; printMode(); }
    else if (ch == '0') { edgeCount = 0; Serial.println("카운트 초기화 → 0"); }
    else if (ch == '?') {
      Serial.print("현재 입력 = "); Serial.print(digitalRead(inputPin));
      Serial.print(", 카운트 = "); Serial.println(edgeCount);
    }
  }

  currentState = digitalRead(inputPin);
  if (currentState != lastState && millis() - lastEdgeTime >= DEBOUNCE_MS) {
    lastEdgeTime = millis();
    bool falling = (lastState == HIGH && currentState == LOW);
    bool counted = (countMode == 'C') ||
                   (countMode == 'F' && falling) ||
                   (countMode == 'R' && !falling);
    if (counted) edgeCount++;

    Serial.print(falling ? "하강 에지 (HIGH→LOW)" : "상승 에지 (LOW→HIGH)");
    if (counted) { Serial.print(" → 카운트 "); Serial.println(edgeCount); }
    else Serial.println();

    lastState = currentState; // 에지를 처리했을 때만 갱신 (디바운스 중 변화는 다음에 다시 판단)
  }
}
