// ============================================================
// CH02 / 패턴 C — 다른 스케치에 STA 연결 기능 추가
// [키워드] WiFi 초기화, setup_wifi
// [동작] WiFi 모드 → 연결 → IP 확인
// [배선] USB; AP 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: ssid/password 수정 후 업로드
// 결과: 시리얼에 IP 출력 (WiFi 연결 완료 확인용)
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <ESP8266WiFi.h>
// GLOBAL: ssid, password
// FUNCTION: setup_wifi
// SETUP: Serial.begin(115200); setup_wifi()
// LOOP: WiFi 모드 → 연결 → IP 확인 (해당 조건문과 처리 부분 복사).
// [수정] SSID/암호 선언 필요. 함수 호출은 setup에 넣고 수신 루프는 기존 기능 유지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>

// ===== [2. GLOBAL] =====
const char* ssid="your_ssid"; // [수정]
const char* password="your_password"; // [수정]

// ===== [3. FUNCTION] =====
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to "); Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("");
  Serial.print("WiFi connected to "); Serial.println(ssid);
  Serial.print("IP address: "); Serial.println(WiFi.localIP());
}


// ===== [4. SETUP] =====
void setup() { Serial.begin(115200); setup_wifi(); }

// ===== [5. LOOP] =====
void loop() {}
