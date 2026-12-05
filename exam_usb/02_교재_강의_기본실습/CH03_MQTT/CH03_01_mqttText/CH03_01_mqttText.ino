/*
 * ==================================================================
 * 코드명   : CH03_01_mqttText
 * 분류     : [수업] 강의 3주 실험 3 (p.40~42) / 교재 실험 3-1 기반 (원문 거의 그대로)
 * 구현 기능: NodeMCU(발행자)가 2초마다 토픽 "nodeMCU/Text"에 "hello world 숫자"를 발행
 *            → 스마트폰 MQTT Dashboard / PC MQTTBox(구독자)에 표시
 * 장/주차  : 3장 MQTT / 3주
 * 출처     : 강의 [3주] p.35~44, 교재 p.96~102 (실험 3-1),
 *            original_code/CH03/CH03-01_mqttText_lec.txt (기준), CH03-01_mqttText_book.txt
 * 준비 부품: NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) 스마트폰 MQTT Dashboard 앱 또는 PC MQTTBox
 * 라이브러리: ESP8266WiFi (코어 내장), PubSubClient (Nick O'Leary)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: Connecting to ... / WiFi connected to <ssid> / IP address: ... /
 *            Attempting MQTT connection...test.mosquitto.org / connected totest.mosquitto.org /
 *            Publish message: hello world 1 / Publish message: hello world 2 ...
 * 인터넷   : 필요 — 시험장 실행 불가 (공용 브로커 test.mosquitto.org:1883)
 *            → 오프라인 대체: 주기 출력 = ../CH01_Serial_String/CH01_14_MillisCount, 보드 간 주기 송신 = ../CH14_LoRa/CH14_03_LoRa_Tx_SimpleMessage
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽, 주기
 * 원본 대비: 강의판 기준. 교재판과는 주석·띄어쓰기, 시리얼 문자열 "WiFiconnected to "(교재 공백 누락)만 다름 → 한 스케치.
 *            ssid/password 자리표시자로. 2000ms 를 PUB_INTERVAL 상수로 뺌(값 동일). 로직 변경 없음.
 *            참고: 그림 속 페이로드 "hello world #503" 과 달리 코드 출력에는 '#'이 없음(원문 불일치, 코드 유지).
 *            참고: publishPayload[50] → 49자 넘는 메시지는 넣지 말 것.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: (2026-12-05 독립 검수) 오프라인 대체 경로 주석 추가 — 코드 변경 없음
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password =  "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커 (또는 "mqtt-dashboard.com")

// 토픽설정------------------------
const char* outTopicText = "nodeMCU/Text"; // 클라이언트 발행 토픽

const unsigned long PUB_INTERVAL = 2000; // 발행 주기(ms)
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체를 생성
PubSubClient client(espClient); // client 인스턴스 생성

unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (char)
int value = 0; // 2초마다 페이로드 증가 값을 저장하는 변수

// 1회 실행: WiFi 접속, 브로커 주소 등록
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// 무한 반복: 연결 유지 + 2초마다 메시지 발행
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (millis() - lastTime > PUB_INTERVAL) { // 2초가 지났는지 확인
    lastTime = millis(); // 현재시간을 이전시간에 저장
    ++value; // 값 증가

    String msgString="hello world "+(String)value;
    publishMessage("text",msgString); // 토픽 발행
  }
}

// String 메시지를 char 배열로 바꾸고 topicKind에 맞는 토픽으로 발행
void publishMessage(String topicKind, String message) {

    message.toCharArray(publishPayload,message.length()+1);
    Serial.print("Publish message: ");
    Serial.println(publishPayload);

    if (topicKind == "text" ) {
        client.publish(outTopicText, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
    }
}

// WiFi STA 모드로 AP에 접속하고 IP 출력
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
   Serial.print("WiFi connected to ");   // 교재판: "WiFiconnected to "
   Serial.println(ssid); // WiFi 네트워크 이름 출력
   Serial.print("IP address: ");
   Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// 브로커에 연결될 때까지 랜덤 ClientID로 재시도 (실패 시 5초 대기)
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
