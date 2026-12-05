/*
 * ==================================================================
 * 코드명   : S05_P2_DeepSleepPotLog
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET05 문제 2  ※ 과제 15주(1) 변형 (타이머 깨우기)
 * 구현 기능: 깊은 수면 20초 ↔ 깨어나서 가변저항 측정 반복 (배터리형 센서 노드 흉내)
 *            ① 깨어날 때마다 "==== BOOT #n ====" + 리셋 원인 출력 (부팅 횟수는 RTC 메모리에 저장 → 수면 후에도 유지)
 *            ② 가변저항(A0) 측정 → "POT=512 (50%) 변화=+30" 출력 (직전 값도 RTC 메모리에 저장)
 *            ③ 3초 동안 LED(D5) 밝기 = 가변저항 값 (PWM) — 이 3초 동안 시리얼 입력을 받음
 *               s → 수면 중지(깨어 있음 모드: 1초마다 POT 출력, g 입력 시 다시 수면)
 *               c → 부팅 횟수 0으로 초기화
 *            ④ LED 끄고 "20초 동안 깊은 수면" 출력 → ESP.deepSleep(20초)
 * 장/주차  : 15장 수면모드 / 14주 + 6장 아날로그 입력 + 7장 PWM
 * 출처     : 자체 작성 — SET05/PROBLEM.md, task/15.png(과제 15주(1)), ESP.deepSleep 사용법 강의 14주/교재 15장,
 *            RTC 메모리 사용은 02_.../CH15_Sleep/_EXTRA_자체제작/CH15_X01_DeepSleep_ResetReason_RTC 참고(교재 범위 밖 API)
 * 준비 부품: NodeMCU 1, 가변저항 10kΩ 1, LED 1 + 220Ω, 점퍼선 1(D0-RST)
 * 라이브러리: 없음 (코어 내장 ESP 클래스)
 * 핀 연결  : 가변저항 가운데-A0, 양끝-3V3/GND / LED(+)-220Ω-D5(GPIO14), LED(-)-GND
 *            **업로드가 끝난 뒤** D0(GPIO16) ↔ RST 연결 (연결한 채로는 업로드 실패할 수 있음)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (깨어난 직후 3초 안에) s  /  c   — 깨어 있음 모드에서 g
 * 예상 출력: ==== BOOT #3 ====
 *            리셋 원인: Deep-Sleep Wake
 *            POT=512 (50%) 변화=+30
 *            3초 동안 입력 대기 (s=깨어있기, c=횟수초기화)
 *            20초 동안 깊은 수면
 *            (s 입력 시) 깨어 있음 모드 — g 입력 시 수면 / POT=530 (51%) (1초마다)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_SEC, WAIT_MS, LED_PIN
 * 원본 대비: 해당 없음(자체 작성)
 * 주의     : 깨어나면 setup()부터 다시 시작 (loop 는 깨어 있음 모드에서만 사용). 일반 전역변수는 매번 초기화됨.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long SLEEP_SEC = 20;      // 깊은 수면 시간(초)
const unsigned long WAIT_MS = 3000;      // 깨어난 뒤 LED 표시 + 입력 대기 시간(ms)
#define LED_PIN D5                       // PWM LED
#define POT_PIN A0
// ===== [수정 구간 끝] =====

const uint32_t RTC_MAGIC = 0x5E7A0005;   // RTC 값이 유효한지 표시하는 약속 값
uint32_t rtcData[3];                     // [0]=MAGIC, [1]=부팅 횟수, [2]=직전 POT 값
bool stayAwake = false;                  // 깨어 있음 모드인지
unsigned long lastTime = 0;

// 퍼센트 문자열 (0~1023 → 0~100%)
String percent(int v) {
  return String(v * 100 / 1023) + "%";
}

// RTC 메모리 읽기 → 부팅 횟수 증가 → 저장
void updateBootCount() {
  ESP.rtcUserMemoryRead(0, rtcData, sizeof(rtcData));
  if (rtcData[0] != RTC_MAGIC) {         // 처음 전원 인가(쓰레기 값)면 초기화
    rtcData[0] = RTC_MAGIC;
    rtcData[1] = 0;
    rtcData[2] = 0;
  }
  rtcData[1]++;
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
}

// 깊은 수면 진입
void goSleep() {
  analogWrite(LED_PIN, 0);
  Serial.println(String(SLEEP_SEC) + "초 동안 깊은 수면");
  delay(100);                            // 출력이 다 나갈 시간
  ESP.deepSleep(SLEEP_SEC * 1000000UL);  // 단위 µs, D0-RST 연결 필요
}

// ===== [시험 수정 구간: 입력 명령] =====
// 대기 중 시리얼 명령 처리
void processCommand(String cmd) {
  if (cmd == "s") {
    stayAwake = true;
    Serial.println("깨어 있음 모드 — g 입력 시 수면");
  } else if (cmd == "c") {
    rtcData[1] = 0;
    ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));
    Serial.println("부팅 횟수 초기화 (다음 부팅 #1)");
  } else if (cmd == "g") {
    stayAwake = false;
    goSleep();
  } else if (cmd.length() > 0) {
    Serial.println("알 수 없는 입력: " + cmd);
  }
}
// ===== [수정 구간 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);
  pinMode(LED_PIN, OUTPUT);
  delay(200);
  Serial.println();
  updateBootCount();
  Serial.println("==== BOOT #" + String(rtcData[1]) + " ====");
  Serial.println("리셋 원인: " + ESP.getResetReason());

  // 가변저항 측정 + 변화량
  int pot = analogRead(POT_PIN);
  int diff = pot - (int)rtcData[2];
  String diffStr = (diff >= 0 ? "+" : "") + String(diff);
  if (rtcData[1] == 1) diffStr = "(첫 측정)";
  Serial.println("POT=" + String(pot) + " (" + percent(pot) + ") 변화=" + diffStr);
  rtcData[2] = pot;
  ESP.rtcUserMemoryWrite(0, rtcData, sizeof(rtcData));

  // 3초 동안 LED 밝기 표시 + 입력 대기
  analogWrite(LED_PIN, pot);
  Serial.println(String(WAIT_MS / 1000) + "초 동안 입력 대기 (s=깨어있기, c=횟수초기화)");
  unsigned long start = millis();
  while (millis() - start < WAIT_MS && !stayAwake) {
    if (Serial.available()) {
      String cmd = Serial.readStringUntil('\n');
      cmd.trim();
      processCommand(cmd);
    }
    delay(10);
  }
  if (!stayAwake) goSleep();             // 수면 → 깨어나면 setup 부터
}

// 깨어 있음 모드에서만 실행
void loop() {
  if (millis() - lastTime >= 1000) {
    lastTime = millis();
    int pot = analogRead(POT_PIN);
    analogWrite(LED_PIN, pot);
    Serial.println("POT=" + String(pot) + " (" + percent(pot) + ")");
  }
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    processCommand(cmd);
  }
}
