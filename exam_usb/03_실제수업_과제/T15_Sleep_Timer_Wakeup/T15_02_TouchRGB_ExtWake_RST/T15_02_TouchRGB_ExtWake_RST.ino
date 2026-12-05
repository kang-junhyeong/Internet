/*
 * ==================================================================
 * 코드명   : T15_02_TouchRGB_ExtWake_RST
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 15주(1) 변형: "타이머 깨우기" 대신 "외부 깨우기"(터치스위치 → RST)
 * 구현 기능: T15_01 과 같음(기본 빨강, 1 = 하강 에지 / 2 = 상승 에지 색 변화, 빨→초→파→백→끄기) +
 *            시리얼 "3" → 무기한 깊은 절전모드 ESP.deepSleep(0) → 깨우기 터치스위치(S→RST)를 터치했다 떼면 재시작 → 빨간색
 *            시리얼 "4" → 40초 타이머 깨우기도 남겨 둠 (D0↔RST 연결 시에만 동작, 아래 배선 주의)
 *            깨어난 뒤 리셋 원인(ESP.getResetReason())을 출력
 * 장/주차  : 15장 수면모드 / 과제 15주(1) 변형 (15주(2) 사진은 없음 — 외부 깨우기 과제일 가능성 대비)
 * 출처     : original_code/CH15/CH15-03_DeepSleepExternalWake_book.txt (터치 S→RST, ESP.deepSleep(0)),
 *            survey/CH15_Sleep.md (외부 깨우기 = RST 가 LOW→HIGH 상승 에지, 즉 터치에서 손을 떼는 순간 깨어남)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 터치스위치 2 (① 색 변화용 D5, ② 깨우기용 RST)
 *            ※ 터치스위치가 1개뿐이면: ①을 D5 에 꽂고 실험 → "3" 입력 후 S 선을 RST 로 옮겨 깨우기 실험
 *              (또는 보드의 RST 버튼을 눌렀다 떼도 똑같이 깨어남)
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0), 공통 캐소드-GND
 *            터치① S-D5(GPIO14), V-3V3, R-GND  (색 변화 에지 입력)
 *            터치② S-RST, V-3V3, R-GND        (외부 깨우기, 교재 실험 15-2 배선)
 *            ★ D0↔RST 점퍼와 터치②(RST)를 동시에 직접 연결하지 말 것 (출력끼리 충돌).
 *              둘 다 쓰려면 D0-RST 사이에 1kΩ 저항(또는 다이오드, 띠(캐소드) 쪽을 D0)을 넣을 것.
 *            ★ 터치②가 RST 에 연결된 상태에서 깨어 있을 때 터치하면 그냥 리셋됨(정상).
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1 → (터치①) → 3 → (터치② 터치 후 떼기)
 * 예상 출력:
 *   시작: 빨간색 (리셋 원인: External System)
 *   > 3 → RST 핀이 LOW→HIGH 될 때까지 무기한 절전모드로 들어갑니다. (깨우기: 터치② 또는 RST 버튼)
 *   (터치② 떼는 순간) 시작: 빨간색 (리셋 원인: Deep-Sleep Wake)   ← 보드에 따라 External System 으로 나올 수 있음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, TIMER_SLEEP_US
 * 원본 대비: 해당 없음(자체 작성). deepSleep(0) = 무기한 수면(교재 실험 15-2와 동일).
 *            ※ 깊은 수면 중 RST 로 깨워도 리셋 원인이 "Deep-Sleep Wake" 로 나올 수 있어 타이머/버튼 구분이 어려움(실보드 확인 필요).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define RED_PIN   D1        // RGB 빨강 (GPIO5)
#define GREEN_PIN D2        // RGB 초록 (GPIO4)
#define BLUE_PIN  D3        // RGB 파랑 (GPIO0)
#define TOUCH_PIN D5        // 색 변화용 터치스위치① 신호 (GPIO14)
const bool COMMON_ANODE = false;                  // 애노드 공통이면 true
const unsigned long TIMER_SLEEP_US = 40000000UL;  // "4" 타이머 깨우기 시간 40초 (µs)
const unsigned long DEBOUNCE_MS = 50;             // 채터링 무시 시간
// ===== [수정 구간 끝] =====

const int COLOR_COUNT = 5;
String colorName[COLOR_COUNT] = {"빨간색", "초록색", "파란색", "백색", "끄기"};
int colorR[COLOR_COUNT] = {1, 0, 0, 1, 0};
int colorG[COLOR_COUNT] = {0, 1, 0, 1, 0};
int colorB[COLOR_COUNT] = {0, 0, 1, 1, 0};

int colorIndex = 0;             // 현재 색
int edgeMode = 0;               // 0 = 입력 전, 1 = 하강 에지, 2 = 상승 에지
int lastTouch = HIGH;           // 이전 터치 입력 값
unsigned long lastEdgeTime = 0; // 마지막 에지 시각

// RGB LED 켜기/끄기 (1 = 켜기)
void RGBLED_Display(int r, int g, int b) {
  if (COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(RED_PIN, r ? HIGH : LOW);
  digitalWrite(GREEN_PIN, g ? HIGH : LOW);
  digitalWrite(BLUE_PIN, b ? HIGH : LOW);
}

// 현재 색 표시 + 이름 출력
void showColor() {
  RGBLED_Display(colorR[colorIndex], colorG[colorIndex], colorB[colorIndex]);
  Serial.println("색: " + colorName[colorIndex]);
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(TOUCH_PIN, INPUT);
  lastTouch = digitalRead(TOUCH_PIN);
  colorIndex = 0;
  RGBLED_Display(1, 0, 0);          // 기본 빨간색
  delay(100);
  Serial.println();
  Serial.println("시작: 빨간색 (리셋 원인: " + ESP.getResetReason() + ")");
  Serial.println("1 = 하강 에지, 2 = 상승 에지, 3 = 무기한 절전(외부 깨우기), 4 = 40초 절전(타이머 깨우기, D0-RST 필요)");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: 명령 처리] =====
    if (cmd == "1") {
      edgeMode = 1;
      Serial.println("[모드] 1 = 하강 에지(HIGH→LOW)에서 색 변화");
    } else if (cmd == "2") {
      edgeMode = 2;
      Serial.println("[모드] 2 = 상승 에지(LOW→HIGH)에서 색 변화");
    } else if (cmd == "3") {
      Serial.println("RST 핀이 LOW→HIGH 될 때까지 무기한 절전모드로 들어갑니다. (깨우기: 터치② 또는 RST 버튼)");
      RGBLED_Display(0, 0, 0);
      delay(300);
      ESP.deepSleep(0);             // 무기한 수면 (교재 실험 15-2)
    } else if (cmd == "4") {
      Serial.println("40초 동안 깊은 절전모드로 들어갑니다. (D0-RST 연결 필요)");
      RGBLED_Display(0, 0, 0);
      delay(300);
      ESP.deepSleep(TIMER_SLEEP_US);
    } else if (cmd.length() > 0) {
      Serial.println("알 수 없는 입력: " + cmd + "  (1/2/3/4)");
    }
    // ===== [명령 처리 끝] =====
  }

  // 터치① 에지 검출 (폴링)
  int currentTouch = digitalRead(TOUCH_PIN);
  if (currentTouch != lastTouch && millis() - lastEdgeTime >= DEBOUNCE_MS) {
    lastEdgeTime = millis();
    bool falling = (lastTouch == HIGH && currentTouch == LOW);
    bool rising  = (lastTouch == LOW && currentTouch == HIGH);
    lastTouch = currentTouch;
    if ((edgeMode == 1 && falling) || (edgeMode == 2 && rising)) {
      colorIndex = (colorIndex + 1) % COLOR_COUNT;
      Serial.print(falling ? "하강 에지 → " : "상승 에지 → ");
      showColor();
    }
  }
}
