/*
 * ==================================================================
 * 코드명   : CH05_06_PIR_MQTT
 * 분류     : [수업] 강의 5주 MQTT PIR 동작감지 센서 제어 기반 (강의 전용)
 * 구현 기능: PIR 상승/하강 에지에서 LED ON/OFF + MQTT로 nodeMCU/pirState(문자열), nodeMCU/ledState("1"/"0") 발행
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 강의 [5주] 디지털입력 p.13~22 / original_code/CH05/CH05-06_PIR_MQTT_lec.txt
 * 준비 부품: NodeMCU 1, PIR SEN0171 1, LED 1, 220Ω 1, MQTT Dashboard 앱(Text 위젯 PIR상태, Gauge 위젯 LED상태)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : PIR 출력 - D4(GPIO2), Vcc - 3V3, GND - GND / D5(GPIO14) - 220Ω - LED - GND
 * 시리얼   : 115200 bps
 * 입력 예시: 센서 앞에서 움직이기
 * 예상 출력: MOTION DETECTED!!! / Publish message: 움직임이 감지되었읍니다. / Publish message: 1
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → MQTT 없는 대체: CH05_05_PIR_LED, _EXTRA_자체제작/CH05_X04_PIR_AutoLight_Hold
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 핀
 * 원본 대비: SSID/비밀번호 자리표시자로 교체. 로직 변경 없음. 메시지 "되었읍니다"(원문 표기) 유지.
 *            주의: publishPayload[50] — 한글은 글자당 3바이트(UTF-8)라 메시지를 길게 바꾸면 넘침(16자 이내 권장).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의

const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* outTopicPirState = "nodeMCU/pirState"; // 클라이언트 발행 토픽
const char* outTopicLedState = "nodeMCU/ledState"; // 클라이언트 발행 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수

boolean lastPirStatus=LOW; //이전 PIR 상태
boolean currentPirStatus=LOW; //현재 PIR 상태

// 핀 설정, WiFi 접속, MQTT 서버 등록
void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정
  pinMode(ledPin, OUTPUT); // LED 핀 출력 설정
  digitalWrite(ledPin, LOW); // LED off
  Serial.begin(115200); // 통신속도 설정

  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// MQTT 연결 유지 + PIR 에지 검출 → LED 제어·발행
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  currentPirStatus=digitalRead(motionSensorPin); //현재 PIR 센서 상태 읽음

  if(lastPirStatus==LOW && currentPirStatus==HIGH) { //움직임 감지 (LOW to HIGH)
    Serial.println("MOTION DETECTED!!!");
    digitalWrite(ledPin, HIGH);   // LED 켜기
    publishMessage("pirState","움직임이 감지되었읍니다.");
    publishMessage("ledState","1");
  }
  if(lastPirStatus==HIGH && currentPirStatus==LOW) { //출력시간종료 (HIGH to LOW)
    Serial.println("출력시간종료!!!");
    digitalWrite(ledPin, LOW);   // LED 끄기
    publishMessage("pirState","PIR 하이 기간이 종료되었읍니다.");
    publishMessage("ledState","0");
    Serial.println("======================");
  }

  lastPirStatus=currentPirStatus; //이전 PIR 상태를 현재 PIR 상태로 변경
}

// state 이름("pirState"/"ledState")에 따라 해당 토픽으로 message 발행
void publishMessage(String state, String message) {
    message.toCharArray(publishPayload,message.length()+1);
    Serial.print("Publish message: ");
    Serial.println(publishPayload);
    if (state == "pirState" ) {
        client.publish(outTopicPirState, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
    }
    else if (state == "ledState" ){
        client.publish(outTopicLedState, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
    }
}

// WiFi STA 모드로 AP에 접속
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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// MQTT 브로커에 접속될 때까지 재시도 (발행만 하므로 구독 없음)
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

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}
