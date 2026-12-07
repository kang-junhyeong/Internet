#include <ESP8266WiFi.h>                         // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>                        // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <Ticker.h>                              // Ticker 라이브러리 삽입
const int ledPin = 14;                           // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2;                   // D4 PIR 센서가 연결된 핀 번호 정의
const char* ssid = "DICE_A411_01";               //WiFi 네트워크 이름 넣기
const char* password = "";           // WiFi 네트워크 비번 넣기
const char* mqtt_server = "mqtt-dashboard.com";  //mqtt 브로커
// 토픽설정------------------------
const char* outTopicPirState = "pgt3925/pirState";  // 클라이언트 발행 토픽
const char* outTopicLedState = "pgt3925/ledState";  // 클라이언트 발행 토픽
WiFiClient espClient;
PubSubClient client(espClient);   // client 인스턴스 생성
char publishPayload[50];          // 발생 메시지 페이로드를 저장하는 변수
boolean motionDetection = false;  // 움직임 감지 플래그
boolean timerEnd = false;         // 10초 감지 플래그
boolean timerProgress = false;    // 시간 경과 표시
#define timeSeconds 10            // 10초 설정
Ticker timer2;                    // Ticker 객체 생성
volatile int count = 0;           // 10초를 카운트하기 위한 변수
void setup() {
  pinMode(motionSensorPin, INPUT);  // PIR 센서를 입력으로 설정
  // 하드웨어 인터럽트 사용, ISR 지정, 상승에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);
  pinMode(ledPin, OUTPUT);              // LED 핀 출력 설정
  digitalWrite(ledPin, LOW);            // LED off
  Serial.begin(115200);                 // 통신속도 설정
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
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
  Serial.println(WiFi.localIP());  //DHCP에 의해 ESP 모듈에 할당죈 IP 출력
}
// 움직임이 감지되면 호출되는 하드웨어 인터럽트 서비스 루틴(ISR), 타이머 시작
ICACHE_RAM_ATTR void detectsMovement() {
  motionDetection = true;          // 움직임 갑지
  timer2.attach(1, printCounter);  // 1초 타이머 시작
  count = 0;                       // 타이머 카운터 초기화
}
// 타이머 인터럽트 서비스 루틴(ISR), 10초 체크
void printCounter() {
  count++;                     // 타이머 카운터 증가
  if (count == timeSeconds) {  //설정시간에 도달
    timer2.detach();           // 타이머 종료
    timerEnd = true;           // 타이머 10초 도달
  }
  timerProgress = true;  // 타이머 경과시간 표시
}
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();                                             //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
  if (motionDetection) {                                     // 움직임이 감지된 경우
    Serial.println("MOTION DETECTED!!!");                    // 문자열 출력
    digitalWrite(ledPin, HIGH);                              // LED 켜기
    publishMessage("pirState", "움직임이 감지되었읍니다.");  // 토픽 발행
    publishMessage("ledState", "1");                         // 토픽 발행
    motionDetection = false;                                 // 움직임 감지 플래그 초기화
  }
  if (timerProgress) {  // 경과 시간 표시
    Serial.print("Counter : ");
    Serial.println(count);
    publishMessage("ledState", String(count));  // 토픽 발행
    timerProgress = false;                      // 시간 경과 표시 플래그 초기화
  }
  if (timerEnd) {  // 10초 감지된 경우
    Serial.println("10초가 지나 LED를 끔니다 !!!");
    digitalWrite(ledPin, LOW);                                // LED 끄기
    publishMessage("pirState", "10초가 지나 LED를 끔니다.");  // 토픽 발행
    publishMessage("ledState", "0");                          // 토픽 발행
    timerEnd = false;                                         // 10초 감지 플래그 초기화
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
void publishMessage(String state, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  if (state == "pirState") {
    client.publish(outTopicPirState, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
  } else if (state == "ledState") {
    client.publish(outTopicLedState, publishPayload);  // 토픽 발행(토픽에 대한 메시지 발행)
  }
}