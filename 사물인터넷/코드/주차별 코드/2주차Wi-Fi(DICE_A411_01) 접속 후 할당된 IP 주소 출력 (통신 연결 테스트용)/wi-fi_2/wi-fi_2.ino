#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입
const char* ssid = "DICE_A411_01";
const char* password = "";
WiFiServer server(80);
WiFiClient client;
String request = "";
int reqCnt = 0;

void setup() {
  Serial.begin(115200);  // 시리얼모니터와 통신속도 설정
  setup_wifi();          //wifi 네트워크 접속
}

void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);                    // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때 까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  server.begin();  // 서버 시작
  Serial.println("Server started");
}

void parseGetRequest() {
  Serial.print("request: ");  // GET / HTTP/1.1
  Serial.println(request);    // 클라이언트가 서버에 요청한 정보 출력
}
void httpResponse() {
  // HTTP 응답 헤더는 응답코드(e.g. HTTP/1.1 200 OK), content-type, blankline으로 구성
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();  // blank line
  // HTML 웹 페이지 표시
  client.println("<!DOCTYPE HTML>");
  client.println("<html><head>");
  client.println("<link rel='icon' href='data:,'>");  //GET /favicon.ico HTTP/1.1을 피하기 위해 필요
  client.println("<meta http-equiv='refresh' content='10'/>");
  client.println("<title>Welcome Text Webpage</title>");
  client.println("</head>");
  client.println("<body><br><br>");
  client.println("<p align='center'><font size='10' color='greenor'> Hello World!!
  </font></p><br/><br/>");
  client.print("<p align='center'><font size='10' color='red'>");
  client.print(++reqCnt);
  client.println("</font></p>");
  client.println("</body></html>");
  client.println(); // HTTP 응답은 blank line으로 끝남
}

void loop() {
  client = server.available();                  // 클라이언트가 접속하였는지 확인
  if (client) {                                 // 새로운 클라이언트가 연결되었다면,
    Serial.println("New Client.");              // 시리얼모니터에 문자 출력
    boolean currentLineIsBlank = true;          // http 요청은 공백라인으로 끝남
    while (client.connected()) {                // 클라이언트가 연결되어 있다면
      if (client.available()) {                 // 클라이언트로 부터 수신된 읽을 바이트가 있다면,
        char c = client.read();                 // 한 문자를 읽음
        request += c;                           // 요청 변수에 추가
        if (c == '\n' && currentLineIsBlank) {  // http 요청의 끝
          parseGetRequest();                    //수신된 get request를 분석하기 위해 파싱
          httpResponse();                       // HTTP 요청(request)에 대한 응답(response) 전송
          break;                                // 요청 메시지의 요청라인+헤더 부분을 모두 읽으면 break
        }
        if (c == '\n') {               // 개행문자 이면
          currentLineIsBlank = true;   //현재라인이 공백
        } else if (c != '\r') {        // CR 문자가 아니면
          currentLineIsBlank = false;  //현재라인이 공백이 아님
        }
      }
    }
    request = "";   // 변수 초기화
    client.stop();  // 연결 끊음
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}