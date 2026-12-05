/*
 * ==================================================================
 * 코드명   : T04_X1_Serial_PWMFade
 * 분류     : [자체] 과제 4주(2) 응용 — Up/Down 색 전환을 PWM으로 부드럽게(페이드) 바꾸기 (시리얼판)
 * 구현 기능: Up/Down 으로 끄기→빨강→초록→파랑→백색 순환은 원 과제와 같고, 색이 바뀔 때
 *            FADE_MS 동안 FADE_STEPS 단계로 analogWrite 값을 이전 색→새 색으로 서서히 변경.
 *            delay 없이 millis로 처리 → 페이드 중에도 입력 받음(새 입력 시 현재 밝기에서 새 목표로).
 * 장/주차  : 7장 PWM + 4장 / 과제 4주(2) 응용
 * 출처     : survey/TASKS.md 4.png, original_code/CH07/CH07-01_PWM_LEDFade_lec.txt(analogWrite 페이드)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: Up / Down
 * 예상 출력: > Up → 페이드: 끄기 → 빨간색 (500ms) → [Text Log] 빨간색 → (끝) PWM R=1023 G=0 B=0
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, FADE_MS, FADE_STEPS, PWM_MAX, 색 표(colorTable)
 * 원본 대비: 원 과제 digitalWrite → analogWrite 페이드로 확장 (자체 응용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const int PWM_MAX = 1023;                // analogWriteRange 값 (255로 바꿔도 됨)
const unsigned long FADE_MS = 500;       // 페이드 전체 시간(ms)
const int FADE_STEPS = 50;               // 페이드 단계 수
// 상태 0~4 의 목표 색 (R, G, B) — PWM_MAX 기준
int colorTable[5][3] = {
  {0, 0, 0},                   // 0 끄기
  {PWM_MAX, 0, 0},             // 1 빨간색
  {0, PWM_MAX, 0},             // 2 초록색
  {0, 0, PWM_MAX},             // 3 파란색
  {PWM_MAX, PWM_MAX, PWM_MAX}  // 4 백색
};
// ===== [수정 구간 끝] =====

String color[] = {"끄기", "빨간색", "초록색", "파란색", "백색"};
int colorIndex = 0;                 // 현재(목표) 색 상태
int curRGB[3] = {0, 0, 0};          // 지금 출력 중인 PWM 값
int startRGB[3] = {0, 0, 0};        // 페이드 시작 값
int fadeStep = FADE_STEPS;          // 진행 단계 (FADE_STEPS면 페이드 끝)
unsigned long lastTime = 0;         // 마지막 단계 시각

// 현재 PWM 값 출력
void writeRGB() {
  analogWrite(rLedPin, curRGB[0]);
  analogWrite(gLedPin, curRGB[1]);
  analogWrite(bLedPin, curRGB[2]);
}

// 색 상태 이동 + 페이드 시작
void stepColor(int dir) {
  int oldIndex = colorIndex;
  colorIndex = (colorIndex + dir + 5) % 5;
  for (int i = 0; i < 3; i++) startRGB[i] = curRGB[i]; // 지금 밝기에서 출발
  fadeStep = 0;
  lastTime = millis();
  Serial.println("페이드: " + color[oldIndex] + " → " + color[colorIndex] + " (" + String(FADE_MS) + "ms)");
  Serial.println("[Text Log] " + color[colorIndex]);
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(PWM_MAX); // ESP8266 코어 3.x 기본 255 → 명시
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writeRGB();
  Serial.println("\n=== Up / Down (PWM 페이드) ===");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      if (cmd.equalsIgnoreCase("Up")) stepColor(1);
      else if (cmd.equalsIgnoreCase("Down")) stepColor(-1);
      else Serial.println("알 수 없는 명령 (Up/Down)");
    }
  }

  // 페이드 진행: FADE_MS/FADE_STEPS 마다 한 단계 (선형 보간)
  if (fadeStep < FADE_STEPS && millis() - lastTime >= FADE_MS / FADE_STEPS) {
    lastTime = millis();
    fadeStep++;
    for (int i = 0; i < 3; i++) {
      int target = colorTable[colorIndex][i];
      curRGB[i] = startRGB[i] + (long)(target - startRGB[i]) * fadeStep / FADE_STEPS;
    }
    writeRGB();
    if (fadeStep == FADE_STEPS) {
      Serial.println("(끝) PWM R=" + String(curRGB[0]) + " G=" + String(curRGB[1]) + " B=" + String(curRGB[2]));
    }
  }
}
