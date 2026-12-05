/*
 * ==================================================================
 * 코드명   : CH03_02_mqttTextWill
 * 분류     : [수업] 강의 3주 실험 4 (p.46~49) / 교재 실험 3-2 기반 (교재 인쇄 오류는 강의판으로 해결)
 * 구현 기능: CH03_01 + Will 메시지. 브로커 연결(CONNECT) 때 Will 메시지를 등록해 두면
 *            NodeMCU가 비정상 종료(USB 뽑기 등)될 때 브로커가 구독자에게
 *            "Client disconnected abnormally (nodeMCU status offline)"을 발행. Keep Alive 20초.
 * 장/주차  : 3장 MQTT / 3주
 * 출처     : 강의 [3주] p.45~50, 교재 p.103~107 (실험 3-2),
 *            original_code/CH03/CH03-02_mqttTextWill_lec.txt (기준), CH03-02_mqttTextWill_book.txt,
 *            CH03-02_willMsgIncluded_ideShot_lec.txt (교수님 실제 파일 1~14행: 브로커 mqtt-dashboard.com 사용)
 * 준비 부품: NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) MQTT Dashboard 앱 / MQTTBox
 * 라이브러리: ESP8266WiFi (코어 내장), PubSubClient (Nick O'Leary, setKeepAlive 는 2.8 이상)
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (동작 중 USB 를 뽑으면 약 20~30초 뒤 대시보드에 Will 메시지 표시)
 * 예상 출력: ClientID :ESP8266Client-xxxx / connected totest.mosquitto.org / Publish message: hello world 1 ...
 * 인터넷   : 필요 — 시험장 실행 불가
 *            → 오프라인 대체: 상대 끊김 감지는 LoRa 주기 송신+수신 타임아웃으로 흉내 (../CH14_LoRa/CH14_03 + CH14_04 응용)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽, Will 설정
 * 원본 대비: 강의판 기준. 교재판 인쇄 오류 "const booleanwillRetain= true;"(공백 누락 → 컴파일 오류),
 *            willMessage "nodeMCUstatus"(공백 누락), "WiFiconnected to " 는 강의판으로 바로잡힘.
 *            ssid/password 자리표시자로. 2000ms 를 PUB_INTERVAL 상수로. 로직 변경 없음.
 *            주의: willRetain=true + Will 토픽 = 데이터 토픽 → offline 메시지가 브로커에 retained 로 남아
 *            이후 새 구독자가 접속하자마자 받음(원문 그대로). 교수님 실제 파일엔 willTopic "nodeMCU/status" 주석 줄도 있음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 검수 수정: (2026-12-05 독립 검수) 오프라인 대체 경로 주석 추가 — 코드 변경 없음
 * ==================================================================
 */
#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password =  "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커 (교수님 실제 파일: "mqtt-dashboard.com")

// 토픽설정------------------------
const char* outTopicText = "nodeMCU/Text"; // 클라이언트 발행 토픽

// Will 메시지 설정
const char* willTopic = "nodeMCU/Text";    // (교수님 파일 주석 줄: "nodeMCU/status")
const int willQos = 1;
const boolean willRetain = true;            // [수정] 교재 "const booleanwillRetain" 은 컴파일 오류
const char* willMessage = "Client disconnected abnormally (nodeMCU status offline)";

const unsigned long PUB_INTERVAL = 2000; // 발행 주기(ms)
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체를 생성
PubSubClient client(espClient); // client 인스턴스 생성

unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (char)
int value = 0; // 2초마다 페이로드 증가 값을 저장하는 변수

// 1회 실행: WiFi 접속, 브로커 주소 등록, Keep Alive 설정
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setKeepAlive(20);  // Keep-alive 값을 20초로 설정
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
   Serial.print("WiFi connected to ");
   Serial.println(ssid); // WiFi 네트워크 이름 출력
   Serial.print("IP address: ");
   Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// 브로커에 Will 메시지를 등록하며 연결, 실패 시 5초 후 재시도
void reconnect() {

  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 랜덤 숫자 추가

    Serial.print("ClientID :");
    Serial.println(clientId);

    if (client.connect(clientId.c_str(), willTopic,willQos,willRetain,willMessage)) { // 클라이언트 연결을 성공하였다면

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
