#include <ESP8266WiFi.h>                         // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>                        // MQTT로 Pub/Sub를 하는 라이브러리 삽입
const char* ssid = "DICE_A411_01";               //WiFi 네트워크 이름
const char* password = "";                       // WiFi 네트워크 비번
const char* mqtt_server = "mqtt-dashboard.com";  //mqtt 브로커
// 토픽설정------------------------
char* outTopicTouchNum = "pgt3925/touchNum";  // 클라이언트 발행 토픽
char* outTopicLedColor = "pgt3925/ledColor";  // 클라이언트 발행 토픽
WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성
char publishPayload[50];         // 발생 메시지 페이로드를 저장하는 변수
const int touchSensorPin = 2;    // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin = 5;           // D1 3색 LED 중 빨강색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4;           // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0;           // D3 3색 LED 중 파랑강색 LED와 연결된 핀 번호 변수 정의

boolean lastTouch = LOW;         //이전 터치스위치 상태
boolean currentTouch = LOW;      //현재 터치스위치 상태

int touchInputNum = 0;  // 0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색
char choice = '1';


String color[] = { "LED 꺼짐", "빨간색", "초록색", "파란색", "백색" };
void setup() {
  Serial.begin(115200);                                                    // 통신속도 설정
  setup_wifi();                                                            // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);                                     // MQTT 서버 연결 정보 등록
  pinMode(touchSensorPin, INPUT_PULLUP);                                   // 터 치 센 서 를입력으로 설정
  pinMode(rLedPin, OUTPUT);                                                // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT);                                                // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT);                                                // bLED를 출력으로 설정
  digitalWrite(rLedPin, LOW);                                              //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);                                              //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);                                              //bLED에 LOW 출력(bLED 끄기)
  Serial.println("=========================================");             // 문자열 출력
  Serial.println("1. 상승에지 (falling edge), 디폴트 ");                   // 문자열 출력
  Serial.println("2. 하강에지 (falling edge)");                            // 문자열 출력
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~2)");  // 문자열 출력
  Serial.println("=========================================");             // 문자열 출력
}
void setup_wifi() {
  // We start by connecting to a WiFi network
  delay(10);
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
  Serial.println(WiFi.localIP());  //DHCP에 의해 ESP 모듈에 할당죈 IP 출력
}
void loop() {
  if (Serial.available()) {  //수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read();  //수신 버퍼에서 1바이트 읽어오기
  }
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();                               //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
  currentTouch = digitalRead(touchSensorPin);  //현재 터치스위치 상태 읽음
  if (lastTouch == HIGH && currentTouch == LOW) {             //터치스위치가 눌려 졌음
    switch (choice) {
      case '1':
        if (currentTouch) touchInputNum++;
        if (touchInputNum == 5) touchInputNum = 0;  // 터치입력이 4의 배수이면 초기화
        break;
      case '2':
        if (!currentTouch) touchInputNum--;
        if (touchInputNum < 0) touchInputNum = 5;  // 터치입력이 4의 배수이면 초기화
        break;
    }
    publishMessage(outTopicTouchNum, String(touchInputNum));
    publishMessage(outTopicLedColor, color[touchInputNum]);
    RGBLED_Display(touchInputNum);  //RGB LED에 순차적으로 HIGH 출력(0:끄기, 1:빨간색, 2:초록색, 3:파란색)
  }
  lastTouch = currentTouch;  //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}

void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    // Create a random client ID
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
void publishMessage(char* topic, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  client.publish(topic, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
}

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);  //rLED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      Serial.println("RGB LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, LOW);   //gLED 끄기
      digitalWrite(bLedPin, LOW);   //bLED 끄기
      Serial.println("빨간색 LED 켜기");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);   //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, LOW);   //bLED 끄기
      Serial.println("초록색 LED 켜기");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);   //rLED 끄기
      digitalWrite(gLedPin, LOW);   //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("파란색 LED 켜기");
      break;

    case 4:
      digitalWrite(rLedPin, HIGH);  //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      Serial.println("백색 LED 켜기");
      break;
  }
}