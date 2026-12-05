/*
 * ==================================================================
 * 코드명   : T10_X2_Serial_HWTimer1_Config
 * 분류     : [자체] 과제 10주 응용 — Ticker 대신 진짜 하드웨어 타이머(timer1) 사용 + 주기·순서를 시리얼로 변경
 * 구현 기능: 원문 "하드웨어 타이머 인터럽트"를 ESP8266 timer1 로 구현 (강의 10주 [실습 3] 방식).
 *            TIM_DIV16 → 5MHz(1틱=0.2us) 이므로 0.2초 = timer1_write(1000000).
 *            터치(FALLING) ISR 안에서 timer1 시작, 뗌(RISING) ISR 안에서 timer1 정지 + LED 즉시 꺼짐.
 *            시리얼 명령: period 500 (타이머 주기 ms, 1~1600), ticks 5 (색 변경까지 틱 수),
 *                         order 1230 (색 순서 숫자열: 0꺼짐 1R 2G 3B 4W, 최대 8개), status
 * 장/주차  : 8·9장 / 과제 10주 응용
 * 출처     : survey/TASKS.md 10.png, original_code/CH09/CH09-03_PIRHWTimer1_lec.txt(timer1_enable/write/disable)
 * 준비 부품: NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음 (timer1_* 는 코어 내장)
 * 핀 연결  : 터치 S-D4(GPIO2) / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: order 3210 / period 100 / ticks 10 / status
 * 예상 출력: > order 3210 → 순서: BLUE GREEN RED 꺼짐 / (터치) [Text Log] BLUE → GREEN → …
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 기본 주기·틱·순서, TOUCH_ACTIVE_LOW
 * 원본 대비: 자체 응용 (교수님 timer1 코드의 ISR에 IRAM_ATTR 추가, ISR 안 Serial 제거)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : timer1_write 최대값 8388607(약 1.67초 @DIV16). 그 이상 주기는 ticks 로 늘릴 것.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean TOUCH_ACTIVE_LOW = true;
volatile unsigned long timerMs = 200;   // 타이머 주기(ms)
volatile int ticksPerStep = 5;          // 몇 틱마다 색 변경
#define MAX_ORDER 8
volatile int colorOrder[MAX_ORDER] = {1, 2, 3, 0}; // RED → GREEN → BLUE → 꺼짐
volatile int orderLen = 4;
// ===== [수정 구간 끝] =====

String color[] = {"꺼짐", "RED", "GREEN", "BLUE", "WHITE"};

volatile boolean touchActive = false;
volatile boolean colorChanged = false;
volatile boolean touchEnd = false;
volatile int intCount = 0;
volatile int stepIdx = 0;

// timer1 시작 (ISR 안에서도 호출 가능)
void IRAM_ATTR startTimer1() {
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); // 80MHz/16 = 5MHz
  timer1_write(timerMs * 5000);                 // ms × 5000틱
}

// 터치 CHANGE ISR
void IRAM_ATTR touchChange() {
  boolean level = digitalRead(touchSensorPin);
  boolean touched = TOUCH_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
  if (touched && !touchActive) {          // 터치(하강 에지) → 타이머 시작
    touchActive = true; intCount = 0; stepIdx = 0; colorChanged = true;
    startTimer1();
  } else if (!touched && touchActive) {   // 뗌(상승 에지) → 타이머 정지 + 즉시 꺼짐
    touchActive = false;
    timer1_disable();
    digitalWrite(rLedPin, LOW); digitalWrite(gLedPin, LOW); digitalWrite(bLedPin, LOW);
    touchEnd = true;
  }
}

// timer1 ISR
void IRAM_ATTR timer1ISR() {
  if (!touchActive) return;
  if (++intCount >= ticksPerStep) {
    intCount = 0;
    stepIdx = (stepIdx + 1) % orderLen;
    colorChanged = true;
  }
}

// RGB LED 색 표시 (0:꺼짐, 1:RED, 2:GREEN, 3:BLUE, 4:WHITE)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

// 현재 설정 출력
void printStatus() {
  String s = "주기 " + String(timerMs) + "ms × " + String(ticksPerStep) + "틱 = " + String(timerMs * ticksPerStep) + "ms마다 / 순서:";
  for (int i = 0; i < orderLen; i++) s += " " + color[colorOrder[i]];
  Serial.println(s);
}

// ===== [시험 수정 구간: 명령 처리] =====
void processCmd(String in) {
  if (touchActive) { Serial.println("터치 중에는 설정 변경 불가"); return; }
  if (in.startsWith("period ")) {
    long v = in.substring(7).toInt();
    if (v >= 1 && v <= 1600) timerMs = v; else Serial.println("1~1600 ms");
  } else if (in.startsWith("ticks ")) {
    int v = in.substring(6).toInt();
    if (v >= 1) ticksPerStep = v; else Serial.println("1 이상");
  } else if (in.startsWith("order ")) {
    String d = in.substring(6); d.trim();
    if (d.length() < 1 || d.length() > MAX_ORDER) { Serial.println("1~8자리"); return; }
    for (unsigned int i = 0; i < d.length(); i++) if (d.charAt(i) < '0' || d.charAt(i) > '4') { Serial.println("숫자 0~4만"); return; }
    for (unsigned int i = 0; i < d.length(); i++) colorOrder[i] = d.charAt(i) - '0';
    orderLen = d.length();
  } else if (in != "status") {
    Serial.println("명령: period <ms> / ticks <n> / order <0~4 숫자열> / status");
    return;
  }
  printStatus();
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  pinMode(touchSensorPin, INPUT);
  timer1_attachInterrupt(timer1ISR);   // 타이머 ISR 지정 (아직 시작 안 함)
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchChange, CHANGE);
  Serial.println("\n=== timer1 하드웨어 타이머판 ===");
  printStatus();
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() > 0) { Serial.println("> " + in); processCmd(in); }
  }
  if (colorChanged) {
    colorChanged = false;
    if (touchActive) {
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("[Text Log] " + color[c]);
    }
  }
  if (touchEnd) {
    touchEnd = false;
    RGBLED_Display(0);
    Serial.println("터치 해제 → [Text Log] 꺼짐");
  }
}
