/*
 * ==================================================================
 * 코드명   : T05_X2_Serial_Interrupt
 * 분류     : [자체] 과제 5주(2) 응용 — 폴링 대신 하드웨어 인터럽트(RISING)로 터치 에지 검출
 * 구현 기능: attachInterrupt(D4, touchOccur, RISING / FALLING). ISR은 플래그만 세우고(디바운스 포함)
 *            loop에서 1/2 방향에 따라 6색 이동 + 시리얼 출력. 시리얼에서 3 입력 시 FALLING으로, 4 입력 시
 *            RISING으로 인터럽트 모드 전환(교재 실험 5-3 의 에지 선택 응용).
 * 장/주차  : 8장 하드웨어 인터럽트 + 5장 / 과제 5주(2) 응용
 * 출처     : survey/TASKS.md 5.png, original_code/CH08/CH08-06_TouchRGB_book.txt(FALLING ISR)
 * 준비 부품: NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2) / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 1 / 2 / 3(FALLING) / 4(RISING)
 * 예상 출력: (터치) [INT] 터치 횟수: 1, 색: 빨간색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, DEBOUNCE_MS, 시작 에지
 * 원본 대비: 자체 응용 (ISR에 IRAM_ATTR + volatile, ISR 안 Serial 금지)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const unsigned long DEBOUNCE_MS = 150; // 이 시간 안의 중복 인터럽트 무시
int edgeMode = RISING;                 // 시작 에지 (원문: 상승 에지)
char choice = '1';
// ===== [수정 구간 끝] =====

volatile boolean touchFlag = false;       // ISR → loop 알림
volatile unsigned long lastIntTime = 0;   // 디바운스용
int touchInputNum = 0;
int colorNum = 0;
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"};

// 인터럽트 서비스 루틴: 플래그만 세움
void IRAM_ATTR touchOccur() {
  unsigned long now = millis();
  if (now - lastIntTime > DEBOUNCE_MS) {
    touchFlag = true;
    lastIntTime = now;
  }
}

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 4 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

// 인터럽트 모드 (재)설정
void setEdge(int mode) {
  detachInterrupt(digitalPinToInterrupt(touchSensorPin));
  edgeMode = mode;
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchOccur, edgeMode);
  Serial.println(edgeMode == RISING ? "인터럽트: RISING(상승 에지)" : "인터럽트: FALLING(하강 에지)");
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  Serial.println("\n1 정방향 / 2 역방향 / 3 FALLING / 4 RISING");
  setEdge(edgeMode);
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in == "1" || in == "2") { choice = in.charAt(0); Serial.println(choice == '1' ? "정방향 모드" : "역방향 모드"); }
    else if (in == "3") setEdge(FALLING);
    else if (in == "4") setEdge(RISING);
  }

  if (touchFlag) {
    touchFlag = false;
    touchInputNum++;
    colorNum = (choice == '1') ? (colorNum + 1) % 6 : (colorNum + 5) % 6;
    RGBLED_Display(colorNum);
    Serial.println("[INT] 터치 횟수: " + String(touchInputNum) + ", 색: " + color[colorNum]);
  }
}
