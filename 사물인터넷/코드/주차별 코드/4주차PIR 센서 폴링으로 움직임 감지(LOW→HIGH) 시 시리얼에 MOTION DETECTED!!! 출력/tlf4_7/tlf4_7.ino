#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

const char* ssid = "DICE_A411_01"; // WiFi 네트워크 명
const char* password = ""; // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com"; // mqtt 브로커

// 토픽설정--------------------------------
const char* inTopic = "pgt3925/LED"; // 클라이언트 구독 토픽
const char* colorRedTopic = "pgt3925/Red"; // Red Led 구독 토픽
const char* colorGreenTopic = "pgt3925/Green"; // Green Led 구독 토픽
const char* colorBlueTopic = "pgt3925/Blue"; // Red Led 구독 토픽
const char* radioTopic = "pgt3925/Radio";
const char* outTopic = "pgt3925/OUT";

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
const int ledPin = 14;
const int rLedPin = 5; // D1 3색 LED 중 빨강색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파랑색 LED와 연결된 핀 번호 변수 정의

String ah = "";
int numup = 0;

// WiFi 연결 함수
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
  Serial.print("WiFi connected to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); // DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// 수신(Subscribe) 메시지 콜백 함수
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) { // 구독메시지 페이로드 출력
    Serial.print((char)payload[i]);
    ah += (char)payload[i];
  }
  Serial.println();
  if (String(topic) == radioTopic) {
    if (ah == "UP") {
      numup = (numup + 1) % 5;
      RGBLED_Display(numup);
      ah="";
    }
    else if (ah == "Down") {
      numup = (numup - 1 + 5) % 5;
      RGBLED_Display(numup);
      ah="";
    }
  }
}
// MQTT 재연결 함수
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 랜덤 숫자 추가

    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);

      client.subscribe(inTopic); // 구독할 토픽 지정
      client.subscribe(colorRedTopic); // 구독할 토픽 지정
      client.subscribe(colorGreenTopic); // 구독할 토픽 지정
      client.subscribe(colorBlueTopic); // 구독할 토픽 지정
      client.subscribe(radioTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

void setup() {
  pinMode(BUILTIN_LED, OUTPUT); // BUILTIN_LED 핀 (D4 핀을 출력으로 설정)
  digitalWrite(BUILTIN_LED, HIGH); // 온보드 LED 끄기

  pinMode(rLedPin, OUTPUT); // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력 설정

  digitalWrite(rLedPin, LOW); // rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW); // gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW); // bLED에 LOW 출력(bLED 끄기)

  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 네트워크 접속
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 가입한(subscribe) 토픽에서 메시지를 받았을 때 호출될 함수 지정
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
}


void RGBLED_Display(int Num){
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      client.publish(outTopic,"LED 끄기");
      break;

    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      client.publish(outTopic,"빨간색");
      break;

    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      client.publish(outTopic,"녹색");
      break;

    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      client.publish(outTopic,"파란색");
      break;

    case 4:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      client.publish(outTopic,"백색");
      break;
  }
}

