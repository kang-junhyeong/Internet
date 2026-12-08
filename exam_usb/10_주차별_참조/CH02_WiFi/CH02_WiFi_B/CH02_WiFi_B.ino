// ============================================================
// CH02 / 패턴 B — 보드 자체 AP에 접속해 웹으로 LED 제어
// [키워드] SoftAP, 오프라인 웹, LED
// [동작] AP 생성 → URL 등록 → 요청 처리
// [배선] LED D5-GND(저항); WiFi 지원 PC 필요
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 업로드 후 PC에서 "NodeMCU_AP" WiFi 접속(암호 12345678) → 브라우저에서 192.168.4.1 접속
//   /on → LED ON, /off → LED OFF
// 결과: 브라우저에 "LED ON" / "LED OFF" 표시, D5 LED 제어
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: <ESP8266WiFi.h>, <ESP8266WebServer.h>
// GLOBAL: ap_ssid, ap_password, ledPin, server
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); WiFi.mode(WIFI_AP); WiFi.softAP(ap_ssid, ap_password); server.on(경로, 처리함수); server.send(200,"text/plain","LED ON"); server.send(200,"text/plain","LED OFF"); server.begin()
// LOOP: AP 생성 → URL 등록 → 요청 처리 (해당 조건문과 처리 부분 복사).
// [수정] AP 이름/암호, 경로, LED 핀 수정. 인터넷 불필요, PC 무선 연결은 필요.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const char* ap_ssid     = "NodeMCU_AP";
const char* ap_password = "12345678";   // 8자 이상
const int ledPin = 14;  // D5
// ===== [수정 구간 끝] =====

ESP8266WebServer server(80);


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("SoftAP IP: " + WiFi.softAPIP().toString());

  server.on("/", [](){
    server.send(200, "text/html",
      "<h1>LED Control</h1>"
      "<a href='/on'>켜기</a> <a href='/off'>끄기</a>");
  });
  server.on("/on",  [](){ digitalWrite(ledPin, HIGH); server.send(200,"text/plain","LED ON");  });
  server.on("/off", [](){ digitalWrite(ledPin, LOW);  server.send(200,"text/plain","LED OFF"); });
  server.begin();
}


// ===== [5. LOOP] =====
void loop() { server.handleClient(); }
