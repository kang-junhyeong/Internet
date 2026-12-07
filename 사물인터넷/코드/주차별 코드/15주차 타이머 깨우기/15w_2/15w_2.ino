#include <ESP8266WiFi.h>                         // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>                        // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include "DHT.h"                                 // DHT 라이브러리 삽입
const int DHTPin = 12;                           // D6 DHT 센서에 연결된 핀 번호 변수 정의
const char* ssid = "DICE_A411_01";               //WiFi 네트워크 이름
const char* password = "";                       // WiFi 네트워크 비번
const char* mqtt_server = "mqtt-dashboard.com";  //mqtt 브로커
// 토픽설정------------------------
const char* outTopicTemp = "pgt3925/DHT/Temp";  // 클라이언트 발행 토픽
const char* outTopicHumi = "pgt3925/DHT/Humi";  // 클라이언트 발행 토픽
WiFiClient espClient;
PubSubClient client(espClient);        // client 인스턴스 생성
#define DHTType DHT22                  // DHT 22 (AM2302)
DHT dht(DHTPin, DHTType);              // DHT 인스턴스 생성
const unsigned long sTime = 30000000;  // 30초
char publishPayload[50];               // 발행 메시지 페이로드를 저장하는 변수
void setup() {
  pinMode(DHTPin, INPUT);               // DHT 센서를 입력으로 설정
  Serial.begin(115200);                 // 통신속도 설정
  dht.begin();                          //DHT 센서 초기화
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
}
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();                    //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
  float h = dht.readHumidity();     // 습도 읽기
  float t = dht.readTemperature();  // 온도 읽기
  // 온도 값이나 습도 값을 읽을 수 있는지 체크
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    return;
  }
  Serial.println();
  Serial.println("Temperature: " + (String)t + " *C ");
  Serial.println("Humidity: " + (String)h + " %");
  String tString = String(t);
  publishMessage("Temp", tString);  // 토픽 발행
  String hString = String(h);
  publishMessage("Humi", hString);  // 토픽 발행
  Serial.println();
  Serial.println("30초 동안 수면모드로 들어 갑니다.");
  delay(300);            // 지연 필요 !!!!
  ESP.deepSleep(sTime);  // 30초 동안 절전모드 진입
}
void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);                    // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}
void publishMessage(String HumiTemp, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  if (HumiTemp == "Humi") {
    client.publish(outTopicHumi, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
  } else if (HumiTemp == "Temp") {
    client.publish(outTopicTemp, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
  }
}
void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 램덤 숫자 추가
    if (client.connect(clientId.c_str())) {   // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());  // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000);  // 재시도하기 전 5초 대기
    }
  }
}