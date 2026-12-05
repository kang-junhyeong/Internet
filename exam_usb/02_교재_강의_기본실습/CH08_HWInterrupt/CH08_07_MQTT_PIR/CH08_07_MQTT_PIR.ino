/*
 * ==================================================================
 * 코드명   : CH08_07_MQTT_PIR
 * 분류     : [수업] 강의 p.21~31 / 교재 [실험 8-5] p.226~232 기반 (최소 수정)
 * 구현 기능: PIR CHANGE 인터럽트 → ISR은 플래그만 세팅 → loop에서 시리얼 출력·LED 제어·MQTT 발행
 *            nodeMCU/pirState : "움직임이 감지되었읍니다." / "PIR 하이 기간이 종료되었읍니다."
 *            nodeMCU/ledState : "1" / "0"
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.24~27, 교재 p.228~231, original_code/CH08/CH08-07_MQTT_PIR_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1, 스마트폰 MQTT Dash 앱
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : PIR 출력-D4(GPIO2), Vcc-3V, GND-GND / LED: D5(GPIO14)-220Ω-LED-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력: MOTION DETECTED!!! → Publish message: 움직임이 감지되었읍니다. → Publish message: 1
 *            End Duration!!! → Publish message: PIR 하이 기간이 종료되었읍니다. → Publish message: 0
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). WiFi 연결 while에서 멈춤
 *            → 시험용은 MQTT 부분을 시리얼/LoRa 출력으로 바꿀 것 (ISR 플래그 구조는 그대로 사용)
 *            → 오프라인 대체 스케치: CH08_05_PIRChangeLED (같은 CHANGE 인터럽트 로직, 시리얼 출력)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 핀
 * 원본 대비: 강의판 기준. 플래그 2개에 volatile 추가(교재판과 동일, 강의 p.7 원칙),
 *            "ICACHE_RAM_ATTR void" → "void IRAM_ATTR"(deprecated 경고 제거),
 *            ssid/password 별표 → "your_ssid"/"your_password" 자리표시자.
 *            (교재판의 "WiFiconnected to " 공백 누락은 강의판 "WiFi connected to " 사용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: (2026-12-05 독립 검수) 오프라인 대체 경로 주석 추가 — 코드 변경 없음
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의

const char* ssid = "your_ssid"; //WiFi 네트워크 이름 넣기
const char* password = "your_password"; // WiFi 네트워크 비번 넣기

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* outTopicPirState = "nodeMCU/pirState"; // 클라이언트 발행 토픽
const char* outTopicLedState = "nodeMCU/ledState"; // 클라이언트 발행 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (한글 1자=3바이트 주의)

volatile boolean motionDetection=false; // 움직임 감지 플래그   [수정] volatile 추가
volatile boolean pirDurationEnd=false; // pir HIGH duration 플래그 [수정] volatile 추가

// 하드웨어 ISR (움직임 감지) — 플래그만 세팅
void IRAM_ATTR detectsMovement() {
  if (digitalRead(motionSensorPin) == HIGH) { // RISING에서 인터럽트 발생
    motionDetection=true;
  }
  else { // FALLING에서 인터럽트 발생
    pirDurationEnd=true;
  }
}

void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정

  // 하드웨어 ISR (CHANGE 모드)
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, CHANGE);

  pinMode(ledPin, OUTPUT); // LED 핀 출력 설정
  digitalWrite(ledPin, LOW); // LED off
  Serial.begin(115200); // 통신속도 설정

  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if(motionDetection) { // 움직임이 감지된 경우
    Serial.println("MOTION DETECTED!!!"); // 문자열 출력
    digitalWrite(ledPin, HIGH); // LED 켜기
    publishMessage("pirState","움직임이 감지되었읍니다.");
    publishMessage("ledState","1");
    motionDetection=false;
  }
  if(pirDurationEnd) { // pir duration 끝이 감지된 경우
    Serial.println("End Duration!!!"); // 문자열 출력
    digitalWrite(ledPin, LOW); // LED 끄기
    publishMessage("pirState","PIR 하이 기간이 종료되었읍니다.");
    publishMessage("ledState","0");
    pirDurationEnd=false;
  }
}

// MQTT 브로커 재접속 함수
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

// state("pirState"/"ledState")에 맞는 토픽으로 message 발행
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
