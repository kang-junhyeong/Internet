// ============================================================
// [코드명] CH02_WiFi
// [패턴] 통합 참조본 — STA 모드 웹서버 (패턴 A 활성)
// [키워드] WiFi, STA, SoftAP, 웹서버, NTP, setup_wifi
// [동작] WiFi STA 연결 → 웹서버 등록 → 요청 처리
// [물리적 배선] USB만 (WiFi 내장)
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: STA 웹서버  → CH02_WiFi_A/CH02_WiFi_A.ino
//   B: SoftAP 웹서버 → CH02_WiFi_B/CH02_WiFi_B.ino  ★ 시험장 가능
//   C: setup_wifi() → CH02_WiFi_C/CH02_WiFi_C.ino
//   D: NTP 시각    → CH02_WiFi_D/CH02_WiFi_D.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// [주의] 패턴 A/C/D: 인터넷(WiFi) 필요 — 시험장 불가
//        패턴 B(SoftAP): 인터넷 불필요 ★ 시험장 사용 가능
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ===== [2. GLOBAL] =====

// ===== [시험 수정 구간] =====
const char* ssid     = "your_ssid";      // [수정] WiFi SSID
const char* password = "your_password";  // [수정] WiFi 비밀번호
// ===== [수정 구간 끝] =====

ESP8266WebServer server(80); // [공통] HTTP 80포트 웹서버 객체

// ===== [3. FUNCTION] =====
// 추가 없음 (server.on 람다 사용)

// ===== [4. SETUP] =====
// [동작] WiFi.begin() 호출 → WiFi.status() == WL_CONNECTED 대기 → server.on 등록 → server.begin()
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);        // [공통] STA 모드: 기존 AP에 연결
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  // [공통] WiFi.status() == WL_CONNECTED 될 때까지 대기
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi connected to " + String(ssid));
  Serial.println("IP: " + WiFi.localIP().toString()); // [예시] "IP: 192.168.0.42"

  // [공통] URL 경로 등록 → 요청 오면 람다 실행
  server.on("/", [](){
    server.send(200, "text/html", "<h1>NodeMCU Hello!</h1>");
  });
  server.begin();
  Serial.println("HTTP server started");
}

// ===== [5. LOOP] =====
// [공통] server.handleClient() — 매 loop마다 반드시 호출해야 클라이언트 요청 처리
void loop() {
  server.handleClient();
}
