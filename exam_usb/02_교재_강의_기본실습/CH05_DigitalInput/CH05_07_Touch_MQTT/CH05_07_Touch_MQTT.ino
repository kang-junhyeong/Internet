/*
 * ==================================================================
 * 코드명   : CH05_07_Touch_MQTT
 * 분류     : [수업] 강의 5주 MQTT 터치센서 모니터링 / 교재 5.5절 실험 "5-4"(번호 중복) 기반
 * 구현 기능: 터치(하강 에지)마다 RGB 색 변경(끄기→빨→초→파) + MQTT로 nodeMCU/touchNum(0~3), nodeMCU/ledColor(색 이름) 발행
 * 장/주차  : 5장 디지털 입력 / 5주 (과제 5주(2)의 기반 코드)
 * 출처     : 강의 [5주] 디지털입력 p.31~41, 교재 p.159~165
 *            original_code/CH05/CH05-07_Touch_MQTT_lec.txt, CH05-07_Touch_MQTT_book.txt
 * 준비 부품: NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 RGB LED 1, 220Ω 3,
 *            MQTT Dashboard 앱(Text 위젯 "3색 RGB 색", Slider 위젯 "터치 회수")
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-220Ω-D1, G-220Ω-D2, B-220Ω-D3, COM-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 터치센서 터치
 * 예상 출력: Publish message: 1 / Publish message: 빨간색 / 빨간색 LED 켜기
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → MQTT 없는 대체(과제 5주(2) 로직): _EXTRA_자체제작/CH05_X03_Touch_RGB_SerialDirection
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 핀, 터치 핀 모드
 * 원본 대비: 강의판 기준(교재판은 "voidpublishMessage" 공백 누락 → 컴파일 오류, "WiFiconnected" 띄어쓰기 누락).
 *            [실질 차이] 터치 핀 모드: 강의 INPUT_PULLUP / 교재 INPUT → TOUCH_PIN_MODE 상수로 선택(기본: 강의 INPUT_PULLUP).
 *            char* outTopic… = "…" (문자열 상수 → char* 변환 경고) → const char*로, publishMessage(const char *topic, …)로 변경.
 *            SSID/비밀번호 자리표시자. 그 외 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* outTopicTouchNum = "nodeMCU/touchNum"; // 클라이언트 발행 토픽
const char* outTopicLedColor = "nodeMCU/ledColor"; // 클라이언트 발행 토픽

const int touchSensorPin=2; // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
#define TOUCH_PIN_MODE INPUT_PULLUP // 강의판 INPUT_PULLUP / 교재판 INPUT
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수

boolean lastTouch=LOW; //이전 터치스위치 상태
boolean currentTouch=LOW; //현재 터치스위치 상태
int touchInputNum=0; //터치센서 입력 횟수를 저장하는 변수 선언
String color[]={"LED 꺼짐","빨간색","초록색","파란색"};

// 시리얼, WiFi, MQTT 서버, 핀 설정
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록

  pinMode(touchSensorPin, TOUCH_PIN_MODE); // 터치센서를 입력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)
}

// WiFi STA 모드로 AP에 접속
void setup_wifi() {

// We start by connecting to a WiFi network
  delay(10);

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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// MQTT 연결 유지 + 터치 하강 에지마다 횟수·색 발행 및 RGB 표시
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
   reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  currentTouch=digitalRead(touchSensorPin); //현재 터치스위치 상태 읽음

  if(lastTouch==HIGH && currentTouch==LOW) { //터치스위치가 눌러졌음
    touchInputNum++; // 터치입력 증가
    if(touchInputNum == 4) touchInputNum=0; // 터치입력이 4의 배수이면 초기화
    publishMessage(outTopicTouchNum,String(touchInputNum)); // 터치입력 횟수 발행
    publishMessage(outTopicLedColor,color[touchInputNum]); // RGB LED색 발행
    RGBLED_Display(touchInputNum); //RGB LED에 색 출력(0:끄기, 1:빨간색, 2:초록색, 3:파란색)
  }

  lastTouch=currentTouch; //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}

// MQTT 브로커에 접속될 때까지 재시도
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // Create a random client ID
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 랜덤 숫자 추가

    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// 지정한 토픽으로 message 발행 (원문 char *topic → const char *topic)
void publishMessage(const char *topic, String message) {

    message.toCharArray(publishPayload,message.length()+1);
    Serial.print("Publish message: ");
    Serial.println(publishPayload);
    client.publish(topic, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
}

// 번호에 맞는 색 출력 + 시리얼 표시 (0:꺼짐, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num){
  switch (Num) {
   case 0 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
       Serial.println("RGB LED 끄기");
     break;
   case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
       Serial.println("빨간색 LED 켜기");
     break;
   case 2 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
       Serial.println("초록색 LED 켜기");
     break;
   case 3 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
       Serial.println("파란색 LED 켜기");
     break;
  }
}
