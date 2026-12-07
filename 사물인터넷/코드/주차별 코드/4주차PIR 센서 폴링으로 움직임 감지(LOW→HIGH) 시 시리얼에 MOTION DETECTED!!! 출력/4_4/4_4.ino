#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의

const char* ssid = "DICE_411_01"; // WiFi 네트워크 이름 넣기
const char* password = ""; // WiFi 네트워크 비번 넣기

const char* mqtt_server = "mqtt-dashboard.com"; // mqtt 브로커

// 토픽설정--------------------------------
const char* inTopic = "pgt3925/LED"; // 클라이언트 구독 토픽

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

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
  }
  Serial.println();

  if ((String)topic == inTopic) { // 구독 토픽확인
    if ((char)payload[0] == '1') { // 페이로드 1이면
      Serial.println("온보드 LED ON, 오프보드 LED ON");
      digitalWrite(BUILTIN_LED, LOW); // 온보드 LED 켬 (Active LOW)
      digitalWrite(ledPin, HIGH); // 오프보드 LED 켬
    } else { // 페이로드 0이면
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
      digitalWrite(BUILTIN_LED, HIGH); // 온보드 LED 끔
      digitalWrite(ledPin, LOW); // 오프보드 LED 끔
    }
  }
}

// MQTT 재연결 함수
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 랜덤 숫자 추가

    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic); // 구독할 토픽 지정
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

void setup() {
  pinMode(BUILTIN_LED, OUTPUT); // 내장 LED 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, LOW); // 초기상태로 오프보드 LED 끔

  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 가입한(subscribe) 토픽에서 메시지를 받았을 때 호출될 함수 지정
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
}