// ============================================================
// CH02 / 패턴 D — NTP 서버에서 시간을 가져와 출력
// [키워드] NTP, 현재 시각
// [동작] WiFi 연결 → NTP 시작 → 시간 갱신
// [배선] USB; AP/인터넷 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: ssid/password 수정 후 업로드
// 결과: 시리얼에 현재 시각 1초마다 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <ESP8266WiFi.h>, <NTPClient.h>, <WiFiUDP.h>
// GLOBAL: ssid, password, ntpUDP, timeClient
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); WiFi.begin(ssid, password); timeClient.begin()
// LOOP: WiFi 연결 → NTP 시작 → 시간 갱신 (해당 조건문과 처리 부분 복사).
// [수정] SSID/암호, 시간대, 갱신 주기 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUDP.h>


// ===== [2. GLOBAL] =====
const char* ssid="your_ssid"; // [수정]
const char* password="your_password"; // [수정]
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 9*3600, 60000); // UTC+9


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  timeClient.begin();
}


// ===== [5. LOOP] =====
void loop() {
  timeClient.update();
  Serial.println(timeClient.getFormattedTime()); // "HH:MM:SS"
  // 날짜 필요: epochTime = timeClient.getEpochTime() → 별도 계산
  delay(1000);
}
