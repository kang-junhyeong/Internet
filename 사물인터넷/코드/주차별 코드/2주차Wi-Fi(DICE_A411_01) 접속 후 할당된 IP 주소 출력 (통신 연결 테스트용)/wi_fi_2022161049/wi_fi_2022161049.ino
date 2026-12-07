#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
const char* ssid = “**********"; //WiFi 네트워크 이름
const char* password = "**********"; // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커
// 토픽설정------------------------
const char* outTopicText = "nodeMCU/Text"; // 클라이언트 발행 토픽
WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (char)
int value = 0; // 2초마다 페이로드 증가 값을 저장하는 변수
void setup() {
Serial.begin(115200); // 통신속도 설정
setup_wifi(); // wifi 설정함수 호출
client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}