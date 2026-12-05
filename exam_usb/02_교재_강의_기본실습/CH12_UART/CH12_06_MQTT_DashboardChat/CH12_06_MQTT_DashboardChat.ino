/*
 * ==================================================================
 * 코드명   : CH12_06_MQTT_DashboardChat
 * 분류     : [수업] 강의 p.26~35 / 교재 실험 12-6 기반 (toCharArray 길이 오류 수정)
 * 구현 기능: 시리얼 모니터 입력 문자열 → MQTT 토픽 nodeMCU/Text 발행,
 *            대시보드가 nodeMCU/TextIn 으로 보낸 문자열 → 시리얼 모니터 출력 (채팅)
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 강의 [12주] p.29~31, 교재 p.363~368 (실험 12-6)
 *            original_code/CH12/CH12-06_MQTT_DashboardChat_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, 스마트폰(MQTT Dashboard 앱)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: hello
 * 예상 출력: nodeMCU/Text : hello  /  Message arrived [nodeMCU/TextIn] hi  → hi
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). 로직 참고용.
 *            오프라인 대체: 보드 2대 채팅은 _EXTRA_자체제작/CH12_X01·X02(UART 직결) 또는 CH14_LoRa/_EXTRA_자체제작/CH14_X02_LoRa_SymmetricChat
 * 수정할 곳: [시험 수정 구간] 검색 → SSID/비밀번호, 브로커, 토픽
 * 원본 대비: 1) toCharArray(publishPayload, StringPayload.length()) → length()+1
 *               (두 번째 인자는 버퍼 크기라 원문은 마지막 글자가 잘림: hello → hell)
 *            2) ssid/password 를 "your_ssid"/"your_password" 자리표시자로 (원문은 ****** 가림)
 *            그 외 로직 원문(강의판) 그대로. 50글자 이상 입력 시 잘림(버퍼 50).
 * 검수 수정: (독립 검수 2026-12-05) 인터넷 없는 대체 스케치 경로 표기 추가 — 코드 변경 없음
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
const char* outTopic = "nodeMCU/Text"; // 클라이언트 발행 토픽
const char* inTopic = "nodeMCU/TextIn"; // 클라이언트 구독 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

String StringPayload=""; // 시리얼 모니터로 부터 받은 문자열을 저장하는 변수
char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수 (char)


void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 가입한(subscribe) 토픽에서 메시지를 받았을 때 호출될 함수 지정
}

// MQTT 연결 유지 + 시리얼 입력을 토픽으로 발행
void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    StringPayload = Serial.readStringUntil('\n'); //수신버퍼에서 커맨드 종료 문자까지 읽음
    Serial.println((String)outTopic+" : "+StringPayload);
    StringPayload.toCharArray(publishPayload,StringPayload.length()+1); //String을 문자배열로 변환 ([수정] +1: 마지막 글자 잘림 방지)
    client.publish(outTopic, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
    StringPayload="";
  }
}

// 구독 토픽 메시지 수신 시 호출 → 시리얼 모니터에 출력
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) { // 구독메시지 페이로드 출력
    Serial.print((char)payload[i]);
  }
  Serial.println();

  if((String)topic == inTopic) { // 구독 토픽확인
    for (int i = 0; i < length; i++) { // 페이로드 값 출력
      Serial.print((char)payload[i]);
    }
    Serial.println();
  }
}

// WiFi 접속 (접속될 때까지 대기)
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

// MQTT 브로커 재접속 + 구독 토픽 등록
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

      client.subscribe(inTopic); // 구독할 토픽 지정

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}
