/*
 * ==================================================================
 * 코드명   : CH01_X12_DelayVsMillis_MultiTask
 * 분류     : [자체] 보충 — delay() 방식과 millis() 방식 멀티태스크 비교
 * 구현 기능: 작업 3개를 동시에 돌림: ① LED 0.5초 점멸 ② 1초마다 카운터 출력 ③ 시리얼 명령 즉시 응답
 *            "M" 입력 → millis 모드(기본): 세 작업이 서로 방해 없이 동작, 명령에 바로 응답
 *            "D" 입력 → delay 모드: delay(500)/delay(1000)에 막혀 명령 응답이 최대 1.5초 늦어짐
 *            "P" 입력 → 응답 속도 확인용 PING (받은 시각 출력)
 * 장/주차  : 1장 시간 함수 (교재 실험 1-6 delay vs 1-7 millis 확장)
 * 출처     : 자체 제작 (기반: CH01_13_DelayCount, CH01_14_MillisCount 의 lastTime 패턴)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: P   /  D   /  P   /  M
 * 예상 출력: [MILLIS] count=5 ... / PONG @ 5123ms / 모드 변경: DELAY / [DELAY] count=6 ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주기
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long LED_INTERVAL   = 500;    // LED 토글 주기(ms)
const unsigned long PRINT_INTERVAL = 1000;   // 카운터 출력 주기(ms)
#define LED_PIN LED_BUILTIN                  // 온보드 LED (부논리)
// ===== [수정 구간 끝] =====

bool useMillis = true;              // true = millis 모드, false = delay 모드
unsigned long lastLedTime = 0;      // 작업① 이전 시각
unsigned long lastPrintTime = 0;    // 작업② 이전 시각
bool ledOn = false;
int count = 0;

// 작업③: 시리얼 명령 처리 (즉시 응답해야 하는 일)
void checkSerial() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "M")      { useMillis = true;  Serial.println("모드 변경: MILLIS"); }
    else if (cmd == "D") { useMillis = false; Serial.println("모드 변경: DELAY"); }
    else if (cmd == "P") { Serial.println("PONG @ " + String(millis()) + "ms"); }
    else if (cmd.length() > 0) Serial.println("명령: M / D / P");
  }
}

// millis 방식: 시간이 됐는지만 확인하고 바로 빠져나옴 (멈추지 않음)
void loopMillis() {
  unsigned long now = millis();
  if (now - lastLedTime >= LED_INTERVAL) {          // 작업①
    lastLedTime = now;
    ledOn = !ledOn;
    digitalWrite(LED_PIN, ledOn ? LOW : HIGH);
  }
  if (now - lastPrintTime >= PRINT_INTERVAL) {      // 작업②
    lastPrintTime = now;
    Serial.println("[MILLIS] count=" + String(++count));
  }
  checkSerial();                                     // 작업③ — 매 반복마다 확인
}

// delay 방식: 기다리는 동안 다른 일을 전혀 못 함
void loopDelay() {
  ledOn = !ledOn;
  digitalWrite(LED_PIN, ledOn ? LOW : HIGH);        // 작업①
  delay(LED_INTERVAL);                              // 여기서 0.5초 멈춤
  Serial.println("[DELAY] count=" + String(++count)); // 작업②
  delay(PRINT_INTERVAL);                            // 여기서 1초 더 멈춤
  checkSerial();                                     // 작업③ — 1.5초에 한 번만 확인됨
}

// 1회 실행: 핀 설정, 안내
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.println();
  Serial.println("M=millis 모드, D=delay 모드, P=응답 확인");
}

// 무한 반복: 현재 모드로 실행
void loop() {
  if (useMillis) loopMillis();
  else loopDelay();
}
