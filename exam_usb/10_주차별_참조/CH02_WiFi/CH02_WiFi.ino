// ============================================================
// CH02_WiFi — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: STA, 웹서버, AP 접속 → CH02_WiFi_A/CH02_WiFi_A.ino
// B: SoftAP, 오프라인 웹, LED → CH02_WiFi_B/CH02_WiFi_B.ino
// C: WiFi 초기화, setup_wifi → CH02_WiFi_C/CH02_WiFi_C.ino
// D: NTP, 현재 시각 → CH02_WiFi_D/CH02_WiFi_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// [실행 방법] 각 패턴 폴더 참조 (CH02_WiFi_A / B / C / D)
// ============================================================

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "your_ssid";
const char* password = "your_password";
// ===== [수정 구간 끝] =====

ESP8266WebServer server(80);

// WiFi STA 연결 후 간단 웹서버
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

void loop() {
  server.handleClient();
}


// ================================================================
//  패턴 B — SoftAP 모드 (인터넷 없이도 동작 ★ 시험장 사용 가능)
//  용도: NodeMCU가 AP가 돼서 PC/폰이 직접 연결 → 웹으로 LED 제어
// ================================================================
/*
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ===== [시험 수정 구간] =====
const char* ap_ssid     = "NodeMCU_AP";
const char* ap_password = "12345678";   // 8자 이상
const int ledPin = 14;  // D5
// ===== [수정 구간 끝] =====

ESP8266WebServer server(80);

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

void loop() { server.handleClient(); }
*/


// ================================================================
//  패턴 C — WiFi 연결 함수 setup_wifi() (MQTT 스케치에서 사용)
//  용도: CH03 MQTT 스케치에 붙여쓰는 WiFi 연결 블록
// ================================================================
/*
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
*/


// ================================================================
//  패턴 D — WiFi 연결 + UDP 시간 동기화 (NTP, 인터넷 필요)
//  용도: 현재 시각을 얻어 LCD 또는 NFC 블록에 쓸 때 (시험장 불가)
// ================================================================
/*
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUDP.h>

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 9*3600, 60000); // UTC+9

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  timeClient.begin();
}

void loop() {
  timeClient.update();
  Serial.println(timeClient.getFormattedTime()); // "HH:MM:SS"
  // 날짜 필요: epochTime = timeClient.getEpochTime() → 별도 계산
  delay(1000);
}
*/
