/*
 * ==================================================================
 * 코드명   : CH04_06_MQTT_LED
 * 분류     : [수업] 강의 4주 MQTT LED 제어 / 교재 실험 4-6 기반
 * 구현 기능: MQTT 토픽 "nodeMCU/LED" 구독, 페이로드 "1"이면 온보드·외부 LED 켜기, 그 외("0")면 끄기
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 강의 [4주] 디지털출력 p.15~22, 교재 p.126~131 (실험 4-6)
 *            original_code/CH04/CH04-06_MQTT_LED_lec.txt, CH04-06_MQTT_LED_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1, 스마트폰 MQTT Dashboard 앱(Toggle 위젯)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : 온보드 LED = D4(GPIO2, LOW=켜짐) / 외부 LED: D5(GPIO14) - 220Ω - LED - GND
 * 시리얼   : 115200 bps
 * 입력 예시: (앱) 토픽 nodeMCU/LED 에 1 또는 0 발행
 * 예상 출력: Message arrived [nodeMCU/LED] 1  →  온보드 LED ON, 오프보드 LED ON
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). 콜백 구조 참고용
 *            → MQTT 없는 대체: CH04_03_SerialLEDCtrl
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, LED 핀
 * 원본 대비: 강의판 기준(교재판은 "온보드LED", "WiFiconnected" 등 문자열 띄어쓰기·주석만 다름).
 *            SSID/비밀번호 "****" → "your_ssid"/"your_password" 자리표시자. 로직 변경 없음.
 *            BUILTIN_LED(구버전 이름)는 원문대로 유지 — 코어에서 LED_BUILTIN과 같은 GPIO2.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin=14; //D5 LED에 연결된 핀 번호 정의

const char* ssid = "your_ssid"; //WiFi 네트워크 이름 넣기
const char* password = "your_password"; // WiFi 네트워크 비번 넣기

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정-------------------------
const char* inTopic = "nodeMCU/LED"; // 클라이언트 구독 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

// 핀 설정, WiFi 접속, MQTT 서버·콜백 등록
void setup() {
  pinMode(BUILTIN_LED, OUTPUT); // 내장 LED 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, LOW); // 초기상태로 오프보드 LED 끔

  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 가입한(subscribe) 토픽에서 메시지를 받았을 때 호출될 함수 지정
}

// MQTT 연결 유지 + 수신 메시지 처리
void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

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

// 구독 토픽 메시지 수신 시 호출: 페이로드 첫 글자 '1'이면 ON, 아니면 OFF
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  for (int i = 0; i < length; i++) { // 구독메시지 페이로드 출력
    Serial.print((char)payload[i]);
  }
  Serial.println();

  if((String)topic == inTopic) { // 구독 토픽확인
    if ((char)payload[0] == '1') { // 페이로드 1이면
      Serial.println("온보드 LED ON, 오프보드 LED ON");
      digitalWrite(BUILTIN_LED, LOW);   // 온보드 LED 켬
      digitalWrite(ledPin, HIGH);  // 오프보드 LED 켬

    } else { // 페이로드 0이면
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
      digitalWrite(BUILTIN_LED, HIGH);  // 온보드 LED 끔
      digitalWrite(ledPin, LOW);  // 오프보드 LED 끔
    }
  }
}

// MQTT 브로커에 접속될 때까지 재시도, 접속되면 토픽 구독
void reconnect() {

  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
      Serial.print("Attempting MQTT connection...");
      Serial.println(mqtt_server);
      String clientId = "ESP8266Client-"; // 클라이언트 Id
      clientId += String(random(0xffff), HEX); // 클라이언트 Id에 램덤 숫자 추가

     if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
        Serial.print("connected to");
        Serial.println(mqtt_server);
        client.subscribe(inTopic); // 구독할 토픽 지정
     }
     else {
        Serial.print("failed, rc=");
        Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
        Serial.println(" try again in 5 seconds");
        delay(5000); // 재시도하기 전 5초 대기
    }
  }
}
