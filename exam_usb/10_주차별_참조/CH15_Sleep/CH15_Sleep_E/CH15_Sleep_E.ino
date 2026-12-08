// ============================================================
// CH15 / 패턴 E — WiFi 모뎀을 끄고 다시 켬
// [키워드] 모뎀 슬립, WiFi 절전
// [동작] WiFi 연결 → sleep → wake → 재연결
// [배선] USB; AP 필요
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <ESP8266WiFi.h>
// GLOBAL: ssid, password
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); WiFi.begin(ssid, password)
// LOOP: WiFi 연결 → sleep → wake → 재연결 (해당 조건문과 처리 부분 복사).
// [수정] SSID/암호/대기 시간 변경. AP 없으면 원본 연결 루프에서 대기.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASS";
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("WiFi 연결 중");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결됨: " + WiFi.localIP().toString());
}


// ===== [5. LOOP] =====
void loop() {
  // 데이터 전송 구간 (WiFi 활성)
  Serial.println("전송 작업 중...");
  delay(1000);

  // 모뎀 수면 (WiFi 끄기)
  WiFi.forceSleepBegin();
  delay(1);  // 반드시 필요
  Serial.println("모뎀 수면 중 (WiFi OFF)...");
  delay(5000);  // 5초 절전

  // 모뎀 깨우기 (코어 3.x: forceSleepWake / 2.x: forceSleepEnd → 동일 함수)
  WiFi.forceSleepWake();
  delay(1);  // 반드시 필요
  Serial.println("모뎀 깨어남 (WiFi ON)");

  // 재연결 대기
  while (WiFi.status() != WL_CONNECTED) { delay(200); }
  Serial.println("WiFi 재연결됨");
}
