#include <ESP8266WiFi.h>                         // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>                        // MQTT로 Pub/Sub를 하는 라이브러리 삽입

const char* ssid = "DICE_A411_01";               // WiFi 네트워크 이름
const char* password = "";                       // WiFi 네트워크 비번
const char* mqtt_server = "mqtt-dashboard.com";  // mqtt 브로커

// 토픽설정------------------------
const char* outTopicText = "pgt3925/Text";  // 클라이언트 발행 토픽
const char* inTopicText = "pgt3925/TextIn";

WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성

unsigned long lastTime = 0;      // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50];         // 발생 메시지 페이로드를 저장하는 변수 (char)
int value = 0;                   // 2초마다 페이로드 증가 값을 저장하는 변수
String StringPayload = "";

const char* willTopic = "pgt3925/Text";
const int willQos = 1;
const boolean willRetain = true;
const char* willMessage = "Client disconnected abnormally (nodeMCU status offline)";

String fint = "";
String lint = "";
String po = "";
int du = 0;
int ffi = 0;
String lti = "";

void setup() {
  Serial.begin(115200);                 // 통신속도 설정
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
  client.setCallback(callback);
  client.setKeepAlive(20);              // Keep-alive 값을 20초로 설정
}

void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);                     // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {   // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  // DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

void callback(char* topic, byte* payload, unsigned int length) {
  if ((String)topic == inTopicText) {       // 구독 토픽확인
    for (int i = 0; i < length; i++) {      // 페이로드 값 출력
      Serial.print((char)payload[i]);
    }
    Serial.println();

    for (int j = 0; j < length; j++) {
      if ((char)payload[j] == '+' || (char)payload[j] == '-' || (char)payload[j] == '*' || (char)payload[j] == '/') {
        po = (char)payload[j];
        du = j;
      }
    }

    for (int j = 0; j < length; j++) {
      if (j < du) {
        fint += (char)payload[j];
      }
      if (du < j) {
        lint += (char)payload[j];
      }
    }

    if (po == "+") {
      ffi = fint.toInt() + lint.toInt();
    }
    if (po == "-") {
      ffi = fint.toInt() - lint.toInt();
    }
    if (po == "*") {
      ffi = fint.toInt() * lint.toInt();
    }
    if (po == "/") {
      if (lint.toInt() != 0) {
        ffi = fint.toInt() / lint.toInt();
      } else {
        ffi = 0;
      }
    }

    lti = String(ffi);
    lti.toCharArray(publishPayload, lti.length() + 1);
    client.publish(outTopicText, publishPayload);

    fint = "";
    lint = "";
    po = "";
    du = 0;
  }
}

void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 램덤 숫자 추가
    if (client.connect(clientId.c_str(), willTopic, willQos, willRetain, willMessage)) {  // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopicText);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());  // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000);  // 재시도하기 전 5초 대기
    }
  }
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();                                     // 클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
  if (Serial.available()) {                          // 수신 버퍼에 수신 데이터가 있는지 확인
    StringPayload = Serial.readStringUntil('\n');    // 수신버퍼에서 커맨드 종료 문자까지 읽음
    
    Serial.println((String)outTopicText + " : " + StringPayload + " : " + fint + po + lint);  // 수신 문자열 출력
    StringPayload.toCharArray(publishPayload, StringPayload.length() + 1);                     // 수신 문자열 길이 출력
    client.publish(outTopicText, publishPayload);
    StringPayload = "";  // 수신문자열 초기화
  }
}