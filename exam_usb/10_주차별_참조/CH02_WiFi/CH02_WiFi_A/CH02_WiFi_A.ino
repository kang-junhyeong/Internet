// ============================================================
// CH02 / 패턴 A — 기존 AP에 연결하고 HTTP 페이지 응답
// [키워드] STA, 웹서버, AP 접속
// [동작] WiFi 연결 → 서버 등록 → 요청 처리
// [배선] USB; AP와 접속 클라이언트 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 스케치 내 ssid/password 수정 후 업로드 → 같은 AP에서 브라우저로 NodeMCU IP 접속
// 결과: 시리얼에 IP 출력, 브라우저에 "NodeMCU Hello!" 표시
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <ESP8266WiFi.h>, <ESP8266WebServer.h>
// GLOBAL: ssid, password, server
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); WiFi.mode(WIFI_STA); WiFi.begin(ssid, password); server.send(200, "text/html", "<h1>NodeMCU Hello!</h1>"); server.begin()
// LOOP: WiFi 연결 → 서버 등록 → 요청 처리 (해당 조건문과 처리 부분 복사).
// [수정] SSID/비밀번호와 server.on 경로 변경. 외부 네트워크 없으면 실행 불가할 수 있음.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const char* ssid     = "your_ssid";
const char* password = "your_password";
// ===== [수정 구간 끝] =====

ESP8266WebServer server(80);

// WiFi STA 연결 후 간단 웹서버

// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi connected to " + String(ssid));
  Serial.println("IP: " + WiFi.localIP().toString());

  server.on("/", [](){
    server.send(200, "text/html", "<h1>NodeMCU Hello!</h1>");
  });
  server.begin();
  Serial.println("HTTP server started");
}


// ===== [5. LOOP] =====
void loop() {
  server.handleClient();
}
