/*
 * ==================================================================
 * 코드명   : T15_01_TouchRGB_DeepSleep40s
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 15주(1) "절전모드 타이머 깨우기" 기본 풀이
 * 구현 기능: 부팅(= 깨어남) 시 기본 빨간색 LED 켜기 (키 입력 없을 때의 기본 상태)
 *            시리얼 "1" → 터치스위치 하강 에지(HIGH→LOW)마다 색 변화
 *            시리얼 "2" → 터치스위치 상승 에지(LOW→HIGH)마다 색 변화
 *            색 순서: 빨간색 → 초록색 → 파란색 → 백색 → 끄기 → 빨간색 … (바뀔 때마다 색 이름 시리얼 출력)
 *            시리얼 "3" → 깊은 절전모드(ESP.deepSleep 40초) → 타이머로 깨어나 setup 부터 다시 시작 → 빨간색
 * 장/주차  : 15장 수면모드 (+5장 디지털 입력) / 과제 15주(1) (task/15.png)
 * 출처     : survey/TASKS.md 15.png, original_code/CH15/CH15-02_DeepSleepTimerWake_book.txt(ESP.deepSleep, D0↔RST),
 *            02_교재_강의_기본실습/CH15_Sleep/_EXTRA_자체제작/CH15_X03 와 같은 로직
 * 준비 부품: NodeMCU 1, 3색 RGB LED(캐소드 공통) 1 + 220Ω 3, 터치스위치(IM120710023) 1, 점퍼선 1(D0-RST)
 * 라이브러리: 없음 (ESP.deepSleep 은 코어 내장)
 * 핀 연결  : RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), 공통 캐소드-GND (교재 표준 RGB 핀)
 *            터치스위치 S-D5(GPIO14), V-3V3, R(GND)-GND
 *              ← 과제에 에지 입력 장치·핀이 없음 → 터치스위치 사용. RGB(D1~D3), D0(깨우기 전용), D4(온보드 LED)와
 *                겹치지 않는 D5 선택
 *            ★ 업로드 "후에" D0(GPIO16) ↔ RST 점퍼 연결 (타이머 깨우기). 다시 업로드할 때는 점퍼를 뺄 것
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (과제 지시. trim() 으로 "Both NL & CR" 도 동작)
 * 입력 예시: 1 → (터치) → 2 → (터치 후 손 떼기) → 3
 * 예상 출력:
 *   시작: 빨간색 (리셋 원인: External System)
 *   1 = 하강 에지 색 변화, 2 = 상승 에지 색 변화, 3 = 40초 깊은 절전모드
 *   > 1 → [모드] 1 = 하강 에지(HIGH→LOW)에서 색 변화
 *   (터치) 하강 에지 → 색: 초록색   (터치) 하강 에지 → 색: 파란색   ... 백색 → 끄기 → 빨간색
 *   > 2 → [모드] 2 = 상승 에지(LOW→HIGH)에서 색 변화   (손 뗄 때) 상승 에지 → 색: 초록색
 *   > 3 → 40초 동안 깊은 절전모드로 들어갑니다.  ... (40초 후) 시작: 빨간색 (리셋 원인: Deep-Sleep Wake)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, SLEEP_US(초 × 1000000), COMMON_ANODE, DEFAULT_MODE
 *            [시험 수정 구간: 명령 처리] → 명령 번호/동작
 * 원본 대비: 해당 없음(자체 작성). "1"/"2" 입력 전(모드 0)에는 터치해도 색이 안 바뀜(빨간색 유지) — DEFAULT_MODE 로 변경 가능.
 *            깊은 수면에서 깨면 RAM 이 초기화되므로 모드도 0 으로 돌아감(과제: 깨어나면 빨간색).
 *            깊은 수면 중에는 GPIO 출력이 유지되지 않으므로 잠들기 전에 LED 를 끔.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define RED_PIN   D1        // RGB 빨강 (GPIO5)
#define GREEN_PIN D2        // RGB 초록 (GPIO4)
#define BLUE_PIN  D3        // RGB 파랑 (GPIO0)
#define TOUCH_PIN D5        // 터치스위치 신호 (GPIO14)
const bool COMMON_ANODE = false;            // 애노드 공통 RGB 면 true (HIGH/LOW 반전)
const unsigned long SLEEP_US = 40000000UL;  // 40초 (단위 µs = 초 × 1,000,000)
const int DEFAULT_MODE = 0;                 // 0: 키 입력 전 터치 무시, 1: 하강 에지, 2: 상승 에지
const unsigned long DEBOUNCE_MS = 50;       // 채터링 무시 시간
// ===== [수정 구간 끝] =====

// 색 순서: 0 빨강, 1 초록, 2 파랑, 3 백색, 4 끄기
const int COLOR_COUNT = 5;
String colorName[COLOR_COUNT] = {"빨간색", "초록색", "파란색", "백색", "끄기"};
int colorR[COLOR_COUNT] = {1, 0, 0, 1, 0};
int colorG[COLOR_COUNT] = {0, 1, 0, 1, 0};
int colorB[COLOR_COUNT] = {0, 0, 1, 1, 0};

int colorIndex = 0;             // 현재 색 (기본 빨강)
int edgeMode = DEFAULT_MODE;    // 1 = 하강 에지, 2 = 상승 에지
int lastTouch = HIGH;           // 이전 터치 입력 값
unsigned long lastEdgeTime = 0; // 마지막 에지 시각 (디바운스)

// RGB LED 에 켜기/끄기 값 출력 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 현재 colorIndex 색을 표시하고 이름 출력
void showColor() {
  RGBLED_Display(colorR[colorIndex], colorG[colorIndex], colorB[colorIndex]);
  Serial.println("색: " + colorName[colorIndex]);
}

// 초기화: 전원 인가·깊은 수면 깨어남 모두 여기서 시작 → 빨간색
void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);       // 터치 모듈은 자체 출력(HIGH/LOW). 일반 버튼이면 INPUT_PULLUP
  lastTouch = digitalRead(TOUCH_PIN);

  colorIndex = 0;                  // 기본 빨간색 (키 입력 안 됨)
  RGBLED_Display(1, 0, 0);
  delay(100);
  Serial.println();
  Serial.println("시작: 빨간색 (리셋 원인: " + ESP.getResetReason() + ")");
  Serial.println("1 = 하강 에지 색 변화, 2 = 상승 에지 색 변화, 3 = 40초 깊은 절전모드");
}

// 반복: 시리얼 명령 처리 + 터치 에지 검출
void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                    // '\r' 제거
    // ===== [시험 수정 구간: 명령 처리] =====
    if (cmd == "1") {
      edgeMode = 1;
      Serial.println("[모드] 1 = 하강 에지(HIGH→LOW)에서 색 변화");
    } else if (cmd == "2") {
      edgeMode = 2;
      Serial.println("[모드] 2 = 상승 에지(LOW→HIGH)에서 색 변화");
    } else if (cmd == "3") {
      Serial.println("40초 동안 깊은 절전모드로 들어갑니다. (D0-RST 연결 확인)");
      RGBLED_Display(0, 0, 0);     // 자는 동안 LED 끔 (깊은 수면 중 GPIO 출력 유지 안 됨)
      delay(300);                  // 출력이 다 나갈 시간
      ESP.deepSleep(SLEEP_US);     // 40초 뒤 D0 → RST 로 재시작 → setup 에서 빨간색
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (1/2/3)");
    }
    // ===== [명령 처리 끝] =====
  }

  // 2) 터치 에지 검출 (폴링)
  int currentTouch = digitalRead(TOUCH_PIN);
  if (currentTouch != lastTouch && millis() - lastEdgeTime >= DEBOUNCE_MS) {
    lastEdgeTime = millis();
    bool falling = (lastTouch == HIGH && currentTouch == LOW);
    bool rising  = (lastTouch == LOW && currentTouch == HIGH);
    lastTouch = currentTouch;

    if ((edgeMode == 1 && falling) || (edgeMode == 2 && rising)) {
      colorIndex = (colorIndex + 1) % COLOR_COUNT;   // 다음 색 (끄기 다음은 빨강)
      Serial.print(falling ? "하강 에지 → " : "상승 에지 → ");
      showColor();
    }
  }
}
