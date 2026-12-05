/*
 * ==================================================================
 * 코드명   : CH02_X02_SoftAP_WebServer_LED
 * 분류     : [자체] 보충 — SoftAP 웹서버(192.168.4.1) + 카운터 + URL로 LED 제어
 * 구현 기능: NodeMCU가 직접 WiFi 핫스팟(SoftAP)이 됨 → 스마트폰/PC를 그 WiFi에 붙이고
 *            브라우저로 http://192.168.4.1 접속. 페이지에 접속 횟수(카운터)와 LED 상태 표시.
 *            http://192.168.4.1/on → LED 켬, /off → LED 끔, / → 상태만 표시. 그 밖의 경로는 404.
 *            교재 실험 2-2(CH02_02)와 같은 WiFiServer/WiFiClient 구조(빈 줄까지 읽고 응답)를 그대로 사용.
 * 장/주차  : 2장 WiFi / 2주 (교재 실험 2-2 를 시험장(공유기·인터넷 없음)용으로 바꾼 것)
 * 출처     : 자체 제작 (기반: CH02_02_WebServerHello, 강의 [2주] p.44 softAP/softAPIP 함수표)
 * 준비 부품: NodeMCU 1, 스마트폰 또는 노트북(브라우저), (선택) LED + 220Ω
 * 라이브러리: ESP8266WiFi (코어 내장)
 * 핀 연결  : 온보드 LED D4(부논리) / (선택) 외부 LED D5(GPIO14) - 220Ω - GND (정논리)
 * 시리얼   : 115200 bps
 * 입력 예시: 폰 WiFi 목록에서 "NodeMCU_AP" 접속(비번 12345678) → 브라우저 192.168.4.1/on
 * 예상 출력: SoftAP 시작: NodeMCU_AP / AP IP: 192.168.4.1 / Server started /
 *            New Client. / 요청라인: GET /on HTTP/1.1 / LED ON / Client disconnected.
 * 인터넷   : 불필요 (시험장 실행 가능 — 공유기도 필요 없음)
 * 수정할 곳: [시험 수정 구간] 검색 → AP 이름/비번(8자 이상), 핀, 경로 문자열
 *            [시험 수정 구간: 요청 처리] 검색 → URL 명령 추가 (예: /blink, /pwm?v=512)
 * 원본 대비: 해당 없음(자체 제작). CH02_02 대비 바뀐 점: WIFI_STA → WIFI_AP + softAP(), 요청라인 파싱,
 *            /on /off 처리, 클라이언트 대기 타임아웃 추가.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ap_ssid     = "NodeMCU_AP";    // SoftAP 이름 (조원끼리 겹치지 않게 바꿀 것)
const char* ap_password = "12345678";      // 8자 이상이어야 WPA2 (짧으면 softAP 실패)
#define LED_PIN     LED_BUILTIN            // 온보드 LED D4 (부논리: LOW=켜짐)
#define EXT_LED_PIN D5                     // 외부 LED (정논리: HIGH=켜짐)
const unsigned long CLIENT_TIMEOUT = 2000; // 요청 수신 최대 대기(ms)
// ===== [수정 구간 끝] =====

WiFiServer server(80); // 서버생성, 포트번호 80 (웹서버)
WiFiClient client;     // 클라이언트 객체
String request="";     // 클라이언트 요청 전체
String requestLine=""; // 요청 첫 줄 (예: GET /on HTTP/1.1)
int reqCnt=0;          // 페이지 요청 횟수
bool ledState=false;   // LED 상태
int httpCode=200;      // 응답 코드 (200 / 404)

// LED 켜기/끄기 (온보드 부논리, 외부 정논리)
void setLed(bool on) {
  ledState = on;
  digitalWrite(LED_PIN, on ? LOW : HIGH);
  digitalWrite(EXT_LED_PIN, on ? HIGH : LOW);
}

// SoftAP 시작 후 서버 시작
void setup_softap() {
  WiFi.mode(WIFI_AP);                       // AP 모드
  bool ok = WiFi.softAP(ap_ssid, ap_password); // (ssid, pass, channel=1, hidden=0, max_conn=4)
  Serial.println("");
  Serial.println(ok ? "SoftAP 시작: " + String(ap_ssid) : "SoftAP 실패 (비번 8자 이상인지 확인)");
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());           // 기본 192.168.4.1
  server.begin();
  Serial.println("Server started");
}

// 1회 실행: 핀, 시리얼, SoftAP
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(EXT_LED_PIN, OUTPUT);
  setLed(false);
  setup_softap();
}

// 무한 반복: 클라이언트 요청 받기 → 처리 → 응답 (교재 실험 2-2 구조)
void loop() {
  client = server.available();  // (코어 3.x 에서는 server.accept() 권장 — 동작 동일)

  if(client) {
    Serial.println("New Client.");
    boolean currentLineIsBlank = true;
    unsigned long startTime = millis();

    while(client.connected() && millis() - startTime < CLIENT_TIMEOUT) { // [추가] 타임아웃
      if(client.available()) {
        char c = client.read();
        request += c;

        if(c == '\n' && currentLineIsBlank) { // http 요청의 끝(빈 줄)
          parseGetRequest();                  // 요청라인 분석 + LED 제어
          httpResponse();                     // 응답 전송
          break;
        }
        if(c == '\n') {
          currentLineIsBlank = true;
        } else if(c != '\r') {
          currentLineIsBlank = false;
        }
      }
    }
    request="";
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}

// 요청 첫 줄에서 경로를 꺼내 명령 실행
void parseGetRequest() {
  int lineEnd = request.indexOf('\r');
  if (lineEnd == -1) lineEnd = request.indexOf('\n');
  requestLine = request.substring(0, lineEnd);     // "GET /on HTTP/1.1"
  Serial.println("요청라인: " + requestLine);

  // 경로 = 첫 공백과 두 번째 공백 사이
  int sp1 = requestLine.indexOf(' ');
  int sp2 = requestLine.indexOf(' ', sp1 + 1);
  String path = (sp1 >= 0 && sp2 > sp1) ? requestLine.substring(sp1 + 1, sp2) : "/";

  httpCode = 200;
  // ===== [시험 수정 구간: 요청 처리] =====
  if (path == "/on")       { setLed(true);  Serial.println("LED ON"); }
  else if (path == "/off") { setLed(false); Serial.println("LED OFF"); }
  else if (path == "/")    { /* 상태만 표시 */ }
  else                     { httpCode = 404; Serial.println("404: " + path); }
  // ===== [요청 처리 끝] =====
  if (httpCode == 200) reqCnt++;
}

// HTTP 응답: 상태라인 + 헤더 + 빈 줄 + HTML
void httpResponse() {
  if (httpCode == 200) client.println("HTTP/1.1 200 OK");
  else                 client.println("HTTP/1.1 404 Not Found");
  client.println("Content-type:text/html; charset=utf-8");
  client.println("Connection: close");
  client.println(); // blank line

  client.println("<!DOCTYPE HTML>");
  client.println("<html><head>");
  client.println("<link rel='icon' href='data:,'>");   // favicon 요청 방지
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<title>NodeMCU SoftAP</title>");
  client.println("</head><body style='text-align:center;font-size:24px'>");

  if (httpCode == 404) {
    client.println("<p>404 Not Found</p><p><a href='/'>처음으로</a></p>");
  } else {
    client.print("<p>접속 횟수: <b style='color:red'>");
    client.print(reqCnt);
    client.println("</b></p>");
    client.print("<p>LED: <b>");
    client.print(ledState ? "ON" : "OFF");
    client.println("</b></p>");
    client.println("<p><a href='/on'><button style='font-size:24px'>LED ON</button></a> ");
    client.println("<a href='/off'><button style='font-size:24px'>LED OFF</button></a></p>");
    client.println("<p><a href='/'>새로고침</a></p>");
  }
  client.println("</body></html>");
  client.println(); // HTTP 응답은 blank line으로 끝남
}
