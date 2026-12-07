#include <ESP8266WiFi.h>                         // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>                        // MQTT로 Pub/Sub를 하는 라이브러리 삽입
const int tmp36TempPin = 0;                      // 온도센서와 연결된 핀번호 변수 정의
const char* ssid = "DICE_A411_01";               //WiFi 네트워크 이름
const char* password = "";                       // WiFi 네트워크 비번
const char* mqtt_server = "mqtt-dashboard.com";  //mqtt 브로커
// 토픽설정------------------------
const char* outTopicTemp = "pgt3925MCU/tmp36/Temp";  // 클라이언트 발행 토픽
WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성
unsigned long lastTime = 0;      // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50];         // 발생 메시지 페이로드를 저장하는 변수 (char)
void setup() {
  Serial.begin(115200);                 // 통신속도 설정
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
}
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();                                               //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
  if (millis() - lastTime > 2000) {                            // 2초가 지났는지 확인
    lastTime = millis();                                       // 현재시간을 이전시간에 저장
    int getTempC = analogRead(tmp36TempPin);                   //아날로그 입력핀에서 AD값 읽음
    float voltage = getTempC * 3.3 / 1023.0;                   // V 단위로 전압값 환산
    float tempC = voltage * 100 - 50;                          // 온도로 환산
    Serial.println(" Temperature : " + String(tempC) + " C");  //온도 출력
    String tempCString = String(tempC);
    publishMessage("tmp36Temp", tempCString);  // 토픽 발행
  }
}
void publishMessage(String topicKind, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  if (topicKind == "tmp36Temp") {
    client.publish(outTopicTemp, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
  }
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
  Serial.println(WiFi.localIP());  //DHCP에 의해 ESP 모듈에 할당된IP 출력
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