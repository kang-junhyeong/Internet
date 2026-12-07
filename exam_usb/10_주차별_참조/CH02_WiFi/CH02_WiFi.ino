// ================================================================
// CH02 WiFi — 주차별 종합 참조
// 시험장 인터넷 불가 → 실제 실행 불가. 구조 참고 / SoftAP 웹서버는 가능.
// ================================================================

// ----------------------------------------------------------------
// [필기] 핵심 개념
// ----------------------------------------------------------------
// WiFi 모드: WIFI_STA (클라이언트), WIFI_AP (소프트웨어 AP), WIFI_AP_STA (둘 다)
// WiFi.begin(ssid, password): AP에 연결
// WiFi.status(): WL_CONNECTED(=3)이면 연결됨
// WiFi.localIP(): 할당받은 IP
// WiFi.mode(WIFI_AP): SoftAP 모드. WiFi.softAP(ssid, password)
// WiFi.softAPIP(): SoftAP IP (기본 192.168.4.1)
// ESP8266WebServer: 웹 요청 처리 라이브러리 (코어 내장)
//   server.on("/경로", 핸들러함수);  server.begin();  server.handleClient();
// NTP: WiFiUDP + NTPClient 라이브러리. 시험장 불가.
// millis(): 부팅 후 경과 ms. 오버플로 약 49일.
// delay(ms): ms 동안 블로킹. 그 동안 WiFi 처리 등 차단됨.
// ----------------------------------------------------------------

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
