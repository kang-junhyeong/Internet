/*
 * ==================================================================
 * 코드명   : CH15_X02_ModemSleep_LED_Basic
 * 분류     : [자체] 보충 — WiFi 공유기·NTP 없이 모뎀 수면 진입/탈출만 확인 (교재 실험 15-4 축소판)
 * 구현 기능: WiFi.forceSleepBegin()(모뎀 수면, WiFi OFF) ↔ WiFi.forceSleepWake()(WiFi ON)를 번갈아 실행.
 *            모뎀 수면 중: 온보드 LED 1초 간격 깜빡 / 깨어 있음: 0.2초 간격 빠르게 깜빡.
 *            CPU는 계속 동작하므로 cycle 변수가 계속 증가(리셋 없음) → 깊은 수면과의 차이 확인.
 *            시리얼 "s" = 즉시 모뎀 수면, "w" = 즉시 깨우기.
 * 장/주차  : 15장 수면모드 / 14주 (보충)
 * 출처     : 자체 제작. modemSleepBegin()/modemSleepWake() 형태는 강의 p.7 / 교재 p.452 (WiFi 재연결 부분 제외)
 * 준비 부품: NodeMCU 1 (온보드 LED 사용, 배선 없음)
 * 라이브러리: ESP8266WiFi(코어 내장)
 * 핀 연결  : 없음 (온보드 LED D4/GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR"
 * 입력 예시: s  /  w
 * 예상 출력: [cycle 1] 모뎀 수면 진입 (WiFi OFF) — 10초
 *            [cycle 1] 모뎀 수면 탈출 (WiFi ON, 공유기 접속 안 함) — 5초
 * 인터넷   : 불필요 (WiFi 공유기 접속도 하지 않음)
 * 수정할 곳: [시험 수정 구간] 검색 → SLEEP_MS, AWAKE_MS, LED 간격
 * 원본 대비: 해당 없음(자체 제작). 원본 modemSleepWake()의 setup_wifi()는 공유기가 필요해서 뺌.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int LED_PIN = LED_BUILTIN;          // 온보드 LED (LOW=켜짐)
const unsigned long SLEEP_MS = 10000;     // 모뎀 수면 유지 시간
const unsigned long AWAKE_MS = 5000;      // 깨어 있는 시간
const unsigned long BLINK_SLEEP = 1000;   // 수면 중 LED 간격
const unsigned long BLINK_AWAKE = 200;    // 깨어 있을 때 LED 간격
// ===== [수정 구간 끝] =====

bool sleeping = false;          // 현재 모뎀 수면 여부
unsigned long stateTime = 0;    // 상태가 바뀐 시각
unsigned long lastBlink = 0;    // LED 마지막 토글 시각
bool ledState = HIGH;           // HIGH = 꺼짐
int cycle = 0;                  // 리셋 없이 계속 증가하는 변수

// 모뎀 수면 시작 (WiFi 끔)
void modemSleepBegin() {
  WiFi.disconnect();       // WiFi AP 연결 해제 (연결 안 했어도 무해)
  WiFi.forceSleepBegin();  // WiFi 종료
  delay(10);               // WiFi가 종료될 때까지 대기
  sleeping = true;
  stateTime = millis();
  cycle++;
  Serial.println("[cycle " + String(cycle) + "] 모뎀 수면 진입 (WiFi OFF) — " + String(SLEEP_MS / 1000) + "초");
}

// 모뎀 수면 탈출 (WiFi 켬, 공유기 접속은 하지 않음)
void modemSleepWake() {
  WiFi.forceSleepWake();   // WiFi 실행
  delay(1);
  sleeping = false;
  stateTime = millis();
  Serial.println("[cycle " + String(cycle) + "] 모뎀 수면 탈출 (WiFi ON, 공유기 접속 안 함) — " + String(AWAKE_MS / 1000) + "초");
}

// 초기화
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ledState);
  WiFi.mode(WIFI_STA);     // 스테이션 모드 (접속은 안 함)
  delay(300);
  Serial.println();
  Serial.println("모뎀 수면 데모: s = 수면, w = 깨우기");
  modemSleepBegin();
}

// 반복: 시간에 따라 수면/탈출 전환 + LED 깜빡임 + 시리얼 명령
void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "s" && !sleeping) modemSleepBegin();
    else if (cmd == "w" && sleeping) modemSleepWake();
  }

  // 2) 자동 전환
  if (sleeping && millis() - stateTime >= SLEEP_MS) modemSleepWake();
  else if (!sleeping && millis() - stateTime >= AWAKE_MS) modemSleepBegin();

  // 3) LED 깜빡임 (수면 중 느리게, 깨어 있으면 빠르게)
  unsigned long interval = sleeping ? BLINK_SLEEP : BLINK_AWAKE;
  if (millis() - lastBlink >= interval) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
  }
}
