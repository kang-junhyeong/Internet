/*
 * ==================================================================
 * 코드명   : C5_05_ModemSleep_WiFiToggle_LED
 * 분류     : [자체] 15장 모뎀 수면 시연 — WiFi 무선부를 주기적으로 끄고/켜며 상태 출력 (AP 접속·인터넷 불필요)
 * 구현 기능: PHASE_SEC 초마다 모뎀 수면 진입(modemSleepBegin: WiFi.disconnect → WiFi.forceSleepBegin) ↔
 *            탈출(modemSleepWake: WiFi.forceSleepWake → WiFi.mode(WIFI_STA)) 을 번갈아 실행.
 *            전환할 때마다 WiFi.getMode() / WiFi.status() 를 숫자+이름으로 출력,
 *            깨어 있는 구간에는 주변 AP 스캔(WiFi.scanNetworks — 접속 아님, 비밀번호 불필요)으로 무선부가 켜졌음을 확인.
 *            온보드 LED 는 1초 간격 깜빡임 계속 (모뎀 수면 중에도 CPU 는 동작함을 보여줌 — 교재 15-4 와 같은 아이디어),
 *            외부 LED(D5) 는 무선부 켜짐 = ON / 모뎀 수면 = OFF.
 *            시리얼 명령: S = 지금 수면, W = 지금 깨우기, A = 자동 전환 ON/OFF, ? = 현재 상태
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 자체 제작 (modemSleepBegin/modemSleepWake: original_code/CH15/CH15-00_SleepSnippets_lec.txt, CH15-05 교재판 —
 *            원문의 setup_wifi()(AP 접속) 대신 WiFi.mode(WIFI_STA) 만 실행해 인터넷 없이 시연)
 * 준비 부품: NodeMCU 1, (선택) LED 1 + 220Ω
 * 라이브러리: ESP8266WiFi(코어 내장)
 * 핀 연결  : 외부 LED D5(GPIO14)-220Ω-GND (선택) / 온보드 LED D4(LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (자동)   /   S   /   W   /   A   /   ?
 * 예상 출력: [12s] 모뎀 수면 진입 → getMode=0(WIFI_OFF) status=7(WL_DISCONNECTED)  LED D5 OFF
 *            [22s] 모뎀 수면 탈출 → getMode=1(WIFI_STA) status=7(WL_DISCONNECTED)  LED D5 ON
 *                  주변 AP 5개 검색됨 (무선부 동작 확인)
 *            ※ status 는 AP 에 접속하지 않으므로 3(WL_CONNECTED)이 되지 않는 것이 정상.
 *            ※ getMode/status 의 실제 숫자는 코어 버전에 따라 다를 수 있음 → 보드로 확인.
 * 인터넷   : 불필요 (AP 접속 안 함, 스캔만)
 * 수정할 곳: [시험 수정 구간] 검색 → PHASE_SEC, SCAN_WHEN_AWAKE, LED 핀
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

// ===== [시험 수정 구간] =====
const unsigned long PHASE_SEC = 10;   // 수면/깨어남 전환 주기(초)
const bool SCAN_WHEN_AWAKE = true;    // 깨어날 때 주변 AP 스캔 (약 2초 걸림)
const int radioLed = 14;              // D5 무선부 상태 LED (HIGH=켜짐), 없으면 -1
const int boardLed = LED_BUILTIN;     // D4 온보드 LED (LOW=켜짐)
// ===== [수정 구간 끝] =====

boolean modemSleeping = false;  // 현재 모뎀 수면 중인지
boolean autoToggle = true;      // 자동 전환
unsigned long lastPhase = 0;    // 마지막 전환 시각
unsigned long lastBlink = 0;    // 온보드 LED 깜빡임 시각
boolean ledState = HIGH;        // 온보드 LED 상태 (HIGH=꺼짐)

// WiFi.getMode() 값 → 이름
String modeName(int m) {
  if (m == WIFI_OFF) return "WIFI_OFF";
  if (m == WIFI_STA) return "WIFI_STA";
  if (m == WIFI_AP) return "WIFI_AP";
  if (m == WIFI_AP_STA) return "WIFI_AP_STA";
  return "?";
}

// WiFi.status() 값 → 이름
String statusName(int s) {
  if (s == WL_IDLE_STATUS) return "WL_IDLE_STATUS";
  if (s == WL_NO_SSID_AVAIL) return "WL_NO_SSID_AVAIL";
  if (s == WL_SCAN_COMPLETED) return "WL_SCAN_COMPLETED";
  if (s == WL_CONNECTED) return "WL_CONNECTED";
  if (s == WL_CONNECT_FAILED) return "WL_CONNECT_FAILED";
  if (s == WL_CONNECTION_LOST) return "WL_CONNECTION_LOST";
  if (s == WL_WRONG_PASSWORD) return "WL_WRONG_PASSWORD";
  if (s == WL_DISCONNECTED) return "WL_DISCONNECTED";
  if (s == WL_NO_SHIELD) return "WL_NO_SHIELD";
  return "?";
}

// 현재 WiFi 상태 한 줄 출력
void printWiFiState(String title) {
  int m = WiFi.getMode();
  int s = WiFi.status();
  Serial.println("[" + String(millis() / 1000) + "s] " + title + " → getMode=" + String(m) + "(" + modeName(m) +
                 ") status=" + String(s) + "(" + statusName(s) + ")  LED D5 " + String(modemSleeping ? "OFF" : "ON"));
}

// 모뎀 수면 시작 (원문 modemSleepBegin 과 동일)
void modemSleepBegin() {
  WiFi.disconnect();       // WiFi AP 연결 해제 (접속 안 했어도 호출 가능)
  WiFi.forceSleepBegin();  // WiFi(무선부) 종료
  delay(10);               // 종료될 때까지 대기
  modemSleeping = true;
  if (radioLed >= 0) digitalWrite(radioLed, LOW);
  printWiFiState("모뎀 수면 진입");
}

// 모뎀 수면 탈출 (원문은 setup_wifi() 로 AP 접속 — 여기서는 STA 모드만 켬)
void modemSleepWake() {
  WiFi.forceSleepWake();   // WiFi(무선부) 실행
  delay(10);
  WiFi.mode(WIFI_STA);     // 스테이션 모드 (AP 접속은 하지 않음)
  modemSleeping = false;
  if (radioLed >= 0) digitalWrite(radioLed, HIGH);
  printWiFiState("모뎀 수면 탈출");
  if (SCAN_WHEN_AWAKE) {
    int n = WiFi.scanNetworks();   // 블로킹 스캔 (약 2초)
    if (n >= 0) Serial.println("      주변 AP " + String(n) + "개 검색됨 (무선부 동작 확인)");
    else Serial.println("      스캔 실패 (" + String(n) + ")");
    WiFi.scanDelete();
  }
}

// 1회 실행
void setup() {
  Serial.begin(115200);
  pinMode(boardLed, OUTPUT);
  digitalWrite(boardLed, ledState);
  if (radioLed >= 0) pinMode(radioLed, OUTPUT);
  WiFi.persistent(false);   // 플래시에 WiFi 설정 저장 안 함
  Serial.println();
  Serial.println("모뎀 수면 시연 시작 (명령: S 수면 / W 깨우기 / A 자동 ON/OFF / ? 상태)");
  WiFi.mode(WIFI_STA);
  if (radioLed >= 0) digitalWrite(radioLed, HIGH);
  printWiFiState("시작 (무선부 켜짐)");
  lastPhase = millis();
}

// 반복: 명령 / 자동 전환 / LED 깜빡임
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim(); cmd.toUpperCase();
    if (cmd == "S" && !modemSleeping) { modemSleepBegin(); lastPhase = millis(); }
    else if (cmd == "W" && modemSleeping) { modemSleepWake(); lastPhase = millis(); }
    else if (cmd == "A") { autoToggle = !autoToggle; lastPhase = millis(); Serial.println("자동 전환 " + String(autoToggle ? "ON" : "OFF")); }
    else if (cmd == "?") printWiFiState(modemSleeping ? "현재: 모뎀 수면 중" : "현재: 무선부 켜짐");
    else if (cmd.length() > 0) Serial.println("명령: S / W / A / ?  (이미 그 상태면 무시)");
  }

  if (autoToggle && millis() - lastPhase >= PHASE_SEC * 1000UL) {
    lastPhase = millis();
    if (modemSleeping) modemSleepWake();
    else modemSleepBegin();
  }

  if (millis() - lastBlink >= 1000) {    // CPU 는 계속 동작 → 온보드 LED 1초 깜빡임
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(boardLed, ledState);
  }
}
