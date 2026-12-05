/*
 * ==================================================================
 * 코드명   : CH09_07_MQTTPIRTicker
 * 분류     : [수업] 강의 p.22~33 / 교재 [실험 9-7] p.252~259 기반 (원문 오류 수정)
 * 구현 기능: PIR RISING 인터럽트 → Ticker 1초 타이머로 10초 동안 LED 켬.
 *            ISR은 플래그(motionDetection, timerProgress, timerEnd)와 count만 바꾸고,
 *            loop에서 시리얼 출력·LED·MQTT 발행 (nodeMCU/pirState, nodeMCU/ledState)
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 강의 [10주] p.25~29, 교재 p.254~257, original_code/CH09/CH09-07_MQTTPIRTicker_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, SEN0171 PIR 1, LED 1, 220Ω 1, 스마트폰 MQTT Dash 앱
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, Ticker(코어 내장)
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND / PIR 출력-D4(GPIO2), Vcc-3V, GND-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (센서 앞에서 손을 흔듦)
 * 예상 출력: MOTION DETECTED!!! → Publish message: 움직임이 감지되었읍니다. → Publish message: 1
 *            Counter : 1 → Publish message: 1 … Counter : 10 → 10초가 지나 LED를 끕니다 !!! → Publish message: 0
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). WiFi 연결 while에서 멈춤
 *            → 시험용은 publishMessage 자리를 Serial/LoRa 출력으로 바꿀 것 (_EXTRA_자체제작/CH09_X04 참고)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 핀, timeSeconds
 * 원본 대비: 강의판 기준. 플래그 3개에 volatile 추가(교재판과 동일),
 *            "ICACHE_RAM_ATTR void" → "void IRAM_ATTR" + setup() 앞에 ISR 함수 선언 추가
 *            (IRAM_ATTR 함수는 자동 프로토타입이 안 되어 setup()에서 쓰면 에러),
 *            ★교재판 "#define timeSeconds10"(컴파일 에러) → "#define timeSeconds 10",
 *            교재판 "WiFiconnected to "(공백 누락) → 강의판 "WiFi connected to ",
 *            ssid/password 별표 → "your_ssid"/"your_password"
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <Ticker.h>  // Ticker 라이브러리 삽입 (ESP8266 코어 내장판)

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED에 연결된 핀 번호 정의
const int motionSensorPin = 2; // D4 PIR 센서가 연결된 핀 번호 정의

const char* ssid = "your_ssid"; //WiFi 네트워크 이름 넣기
const char* password = "your_password"; // WiFi 네트워크 비번 넣기

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* outTopicPirState = "nodeMCU/pirState"; // 클라이언트 발행 토픽
const char* outTopicLedState = "nodeMCU/ledState"; // 클라이언트 발행 토픽

#define timeSeconds 10 // 10초 설정   ← 교재 원문 "#define timeSeconds10"은 에러
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (한글 1자=3바이트 주의)

volatile boolean motionDetection=false; // 움직임 감지 플래그 [수정] volatile
volatile boolean timerEnd=false; // 10초 감지 플래그 [수정] volatile
volatile boolean timerProgress=false; // 시간 경과 표시 [수정] volatile

Ticker timer2; // Ticker 객체 생성
volatile int count = 0;  // 10초를 카운트하기 위한 변수

void IRAM_ATTR detectsMovement(); // [추가] ISR 함수 선언
void printCounter();              // [추가] 타이머 콜백 함수 선언

void setup() {
  pinMode(motionSensorPin, INPUT); // PIR 센서를 입력으로 설정

  // 하드웨어 인터럽트 사용, ISR 지정, 상승에지에서 인터럽트 발생
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);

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

// 움직임이 감지되면 호출되는 하드웨어 인터럽트 서비스 루틴(ISR), 타이머 시작
void IRAM_ATTR detectsMovement() {
  motionDetection=true; // 움직임 감지
  timer2.attach(1, printCounter); // 1초 타이머 시작 (원문 유지: ISR 안 Ticker 시작)
  count=0; // 타이머 카운터 초기화
}

// 타이머 인터럽트 서비스 루틴(ISR), 10초 체크
void printCounter() {
  count++; // 타이머 카운터 증가
  if(count==timeSeconds) { //설정시간에 도달
    timer2.detach(); // 타이머 종료
    timerEnd=true; // 타이머 10초 도달
  }
  timerProgress=true; // 타이머 경과시간 표시
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if(motionDetection) { // 움직임이 감지된 경우
    Serial.println("MOTION DETECTED!!!"); // 문자열 출력
    digitalWrite(ledPin, HIGH); // LED 켜기
    publishMessage("pirState","움직임이 감지되었읍니다."); // 토픽 발행
    publishMessage("ledState","1"); // 토픽 발행
    motionDetection=false; // 움직임 감지 플래그 초기화
  }

  if(timerProgress) { // 경과 시간 표시
    Serial.print("Counter : ");
    Serial.println(count);
    publishMessage("ledState",String(count)); // 토픽 발행
    timerProgress=false; // 시간 경과 표시 플래그 초기화
  }

  if(timerEnd) { // 10초 감지된 경우
    Serial.println("10초가 지나 LED를 끕니다 !!!");
    digitalWrite(ledPin, LOW); // LED 끄기
    publishMessage("pirState","10초가 지나 LED를 끕니다."); // 토픽 발행
    publishMessage("ledState","0"); // 토픽 발행
    timerEnd=false; // 10초 감지 플래그 초기화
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
