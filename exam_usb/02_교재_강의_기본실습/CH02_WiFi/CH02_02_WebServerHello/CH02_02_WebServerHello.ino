/*
 * ==================================================================
 * 코드명   : CH02_02_WebServerHello
 * 분류     : [수업] 강의 2주 p.30~31 / 교재 실험 2-2 기반 (원문 거의 그대로)
 * 구현 기능: NodeMCU를 STA 모드 웹서버(포트 80)로 구동 → 브라우저에 "Hello World!!" 와
 *            10초마다 자동 새로고침되며 1씩 증가하는 숫자 표시. 요청 내용은 시리얼에 출력
 * 장/주차  : 2장 WiFi / 2주
 * 출처     : 강의 [2주] p.26~36, 교재 p.60~65 (실험 2-2 "ES8266_WebServer_Simple"),
 *            original_code/CH02/CH02-02_WebServerHello_lec.txt (기준), CH02-02_WebServerHello_book.txt
 * 준비 부품: NodeMCU 1, WiFi 공유기(AP), PC/스마트폰 브라우저
 * 라이브러리: ESP8266WiFi (코어 내장)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 브라우저 주소창에 시리얼에 찍힌 IP 입력 (예: 192.168.35.143)
 * 예상 출력: Connecting to ... / WiFi connected to <ssid> / IP address: 192.168.x.x / Server started
 *            New Client. / request: GET / HTTP/1.1 ... / Client disconnected.
 * 인터넷   : 불필요(같은 공유기 AP만 있으면 됨). 시험장에 AP가 없으면 SoftAP판
 *            _EXTRA_자체제작/CH02_X02_SoftAP_WebServer_LED 사용
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password
 * 원본 대비: 강의판 기준. 교재판과의 차이는 시리얼 문자열 "WiFiconnected to "(교재, 공백 누락)와 주석뿐 → 한 스케치로 통합.
 *            ssid/password 를 자리표시자 "your_ssid"/"your_password" 로. 로직·HTML 변경 없음.
 *            color='greenor' 는 원문 오타(브라우저가 초록으로 해석)로 그대로 둠.
 *            주의: AP가 없으면 setup_wifi()의 while에서 점(.)만 계속 찍힘(원문 그대로, 타임아웃 없음).
 *            server.available()은 코어 3.x에서 deprecated 경고가 날 수 있으나 컴파일·동작에는 문제 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
// ===== [수정 구간 끝] =====

WiFiServer server(80); // 서버생성, 포트번호 80설정 (웹서버 설정)
WiFiClient client; // 클라이언트 객체 생성
String request=""; //클라이언트가 요청한 Get Request를 저장할 변수
int reqCnt=0; // 값을 저장하는 변수 (초기 값 0)

// 1회 실행: 시리얼 시작, WiFi 접속 및 서버 시작
void setup() {
  Serial.begin(115200); // 시리얼모니터와 통신속도 설정
  setup_wifi(); //wifi 네트워크 접속
}

// 무한 반복: 클라이언트 접속 확인 → 요청 수신(빈 줄까지) → 응답 전송 → 연결 종료
void loop() {
  client = server.available();  // 클라이언트가 접속하였는지 확인

  if(client) { // 새로운 클라이언트가 연결되었다면,
    Serial.println("New Client.");          // 시리얼모니터에 문자 출력

    boolean currentLineIsBlank = true; // http 요청은 공백라인으로 끝남
    while(client.connected()) { // 클라이언트가 연결되어 있다면

      if(client.available()) { // 클라이언트로 부터 수신된 읽을 바이트가 있다면,
        char c = client.read(); // 한 문자를 읽음
        request += c; // 요청 변수에 추가

        if(c == '\n' && currentLineIsBlank) { // http 요청의 끝
          parseGetRequest(); //수신된 get request를 분석하기 위해 파싱
          httpResponse(); // HTTP 요청(request)에 대한 응답(response) 전송
          break; // 요청 메시지의 요청라인+헤더 부분을 모두 읽으면 break
        }
        if(c == '\n') { // 개행문자 이면
          currentLineIsBlank = true; //현재라인이 공백
        } else if(c != '\r') { // CR 문자가 아니면
           currentLineIsBlank = false; //현재라인이 공백이 아님
        }
      }
    }

    request=""; // 변수 초기화
    client.stop(); // 연결 끊음
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}

// WiFi STA 모드로 AP에 접속하고 IP 출력 후 서버 시작
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.mode(WIFI_STA); // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password); // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) { // 접속될 때까지 대기
     delay(500);
     Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");   // 교재판: "WiFiconnected to " (공백 누락)
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
  server.begin(); // 서버 시작
  Serial.println("Server started");
}

// 받은 요청(요청라인+헤더)을 시리얼에 출력
void parseGetRequest() {
  Serial.print("request: "); // GET / HTTP/1.1
  Serial.println(request); // 클라이언트가 서버에 요청한 정보 출력
}

// HTTP 응답(상태라인+헤더+빈 줄+HTML) 전송
void httpResponse() {
  // HTTP 응답 헤더는 응답코드(e.g. HTTP/1.1 200 OK), content-type, blank line으로 구성
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println(); // blank line

  // HTML 웹 페이지 표시
  client.println("<!DOCTYPE HTML>");
  client.println("<html><head>");
  client.println("<link rel='icon' href='data:,'>");//GET /favicon.ico HTTP/1.1을 피하기 위해 필요
  client.println("<meta http-equiv='refresh' content='10'/>");
  client.println("<title>Welcome Text Webpage</title>");
  client.println("</head>");

  client.println("<body><br><br>");
  client.println("<p align='center'><font size='10' color='greenor'> Hello World!!</font></p><br/><br/>");
  client.print("<p align='center'><font size='10' color='red'>");
  client.print(++reqCnt);
  client.println("</font></p>");
  client.println("</body></html>");

  client.println(); // HTTP 응답은 blank line으로 끝남
}
