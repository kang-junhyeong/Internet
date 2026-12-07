#include <ESP8266WiFi.h>   // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>  // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include "DHT.h"

const int tmp36TempPin = 0;  // 온도센서와 연결된 핀번호 변수 정의 (A0)
const int DHTPin = 13;       // D7 DHT 센서에 연결된 핀 번호 변수 정의

#define DHTType DHT22        // DHT 타입 결정 DHT22
DHT dht(DHTPin, DHTType);    // DHT 객체 생성

const char* ssid = "DICE_A411_01";  // WiFi 네트워크 이름
const char* password = "";          // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com";  // MQTT 브로커

// 토픽설정-----------------------
const char* outTopicTemp = "pgt3925/tmp36/Temp";   // TMP36 발행 토픽
const char* outTopicDhtTemp = "pgt3925/dht/Temp";   // DHT22 온도 발행 토픽
const char* outTopicDhtsheh = "pgt3925/dht/sheh";   // DHT22 습도 발행 토픽
const char* inTopicText = "pgt3925/intopic";        // 앱 명령 수신 토픽

WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성

char publishPayload[50];  // 발행 메시지 페이로드를 저장하는 변수

void setup() {
  Serial.begin(115200);                 // 통신속도 설정
  setup_wifi();                         // WiFi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
  client.setCallback(callback);
  client.setKeepAlive(20);

  pinMode(DHTPin, INPUT);
  Serial.println("DHT22 test!");
  dht.begin();  // DHT 센서 초기화
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();              // 클라이언트가 수신 메시지를 처리하고 서버 연결 유지
}

// 메시지 발행 전용 함수 (기존 함수 유지)
void publishMessage(String topicKind, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);

  if (topicKind == "dhtTemp") {
    client.publish(outTopicDhtTemp, publishPayload);
  }
  if (topicKind == "dhtHumi") {
    client.publish(outTopicDhtsheh, publishPayload);
  }
  if (topicKind == "tmp36Temp") {
    client.publish(outTopicTemp, publishPayload);
  }
}

void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to ");
      Serial.println(mqtt_server);
      client.subscribe(inTopicText);  // 명령 수신 토픽 구독 등록
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// MQTT 수신 콜백 함수
void callback(char* topic, byte* payload, unsigned int length) {
  if (String(topic) == inTopicText) {
    String command = "";
    for (unsigned int i = 0; i < length; i++) {
      command += (char)payload[i];
    }
    command.trim();  // 공백 및 줄바꿈 제거

    Serial.print("수신된 명령 [");
    Serial.print(topic);
    Serial.print("] : ");
    Serial.println(command);

    // 센서 값 측정
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    int getTempC = analogRead(tmp36TempPin);
    float voltage = getTempC * 3.3 / 1023.0;
    float tempC = voltage * 100 - 50;

    // 1. dhtTemp 명령 수신 시
    if (command == "dhtTemp") {
      if (!isnan(t)) {
        publishMessage("dhtTemp", String(t));
        Serial.println("DHT22 온도: " + String(t) + " C");
      } else {
        Serial.println("DHT 센서 읽기 실패 !");
      }
    }
    // 2. dhtHumi 명령 수신 시
    else if (command == "dhtHumi") {
      if (!isnan(h)) {
        publishMessage("dhtHumi", String(h));
        Serial.println("DHT22 습도: " + String(h) + " %");
      } else {
        Serial.println("DHT 센서 읽기 실패 !");
      }
    }
    // 3. dhtTempHumi 명령 수신 시 (온도, 습도 둘 다 발행)
    else if (command == "dhtTempHumi") {
      if (!isnan(t) && !isnan(h)) {
        publishMessage("dhtTemp", String(t));
        publishMessage("dhtHumi", String(h));
        Serial.println("DHT22 온습도: " + String(t) + " C / " + String(h) + " %");
      } else {
        Serial.println("DHT 센서 읽기 실패 !");
      }
    }
    // 4. tmp36Temp 명령 수신 시
    else if (command == "tmp36Temp") {
      publishMessage("tmp36Temp", String(tempC));
      Serial.println("TMP36 온도: " + String(tempC) + " C");
    }
  }
}