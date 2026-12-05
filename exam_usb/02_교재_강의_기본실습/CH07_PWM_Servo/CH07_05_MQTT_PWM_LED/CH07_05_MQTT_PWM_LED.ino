/*
 * ==================================================================
 * 코드명   : CH07_05_MQTT_PWM_LED
 * 분류     : [수업] 강의 7주 p.23~30 / 교재 실험 7-5 기반 (SSID 자리표시자만 변경)
 * 구현 기능: MQTT 토픽 nodeMCU/pwmLED 를 구독, 수신 숫자 문자열(0~1023)을 toInt() 해서 LED PWM 밝기 제어
 * 장/주차  : 7장 아날로그 출력 (MQTT) / 7주
 * 출처     : 강의 [7주] p.23~30, 교재 p.205~210 (실험 7-5)
 *            original_code/CH07/CH07-05_MQTT_PWM_LED_lec.txt, CH07-05_MQTT_PWM_LED_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220옴 저항 1, 스마트폰 MQTT Dashboard 앱
 *            (Slider: Min 0, Max 1023, Step 1, Publish to topic nodeMCU/pwmLED)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : D5(GPIO14) - 220옴 - LED(+) / LED(-) - GND
 * 시리얼   : 115200 bps
 * 입력 예시: (앱 슬라이더) 512
 * 예상 출력: Message arrived [nodeMCU/pwmLED] 512
 *            value : 512
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → 오프라인 대체: _EXTRA_자체제작/CH07_X01_Serial_LED_PWM (같은 문자열→toInt→analogWrite 로직)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽, ledPin
 * 원본 대비: 강의본 기준. ssid/password "**********" → "your_ssid"/"your_password" 자리표시자.
 *            (슬라이드 이미지의 굽은 따옴표 “ 는 직선 따옴표 " 로) 그 외 로직 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED가 연결된 핀번호 변수 정의

const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* inTopic = "nodeMCU/pwmLED"; // 클라이언트 구독 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

// 핀·PWM·WiFi·MQTT 초기화
void setup() {
  pinMode(ledPin, OUTPUT); // ledPin을 출력으로 설정
  digitalWrite(ledPin,LOW); // led 끄기
  analogWriteRange(1023); //또는 ,analogWriteResolution(10) 10비트 해상도

  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 가입한(subscribe) 토픽에서 메시지를 받았을 때 호출될 함수 지정
}

// MQTT 연결 유지
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
}

// WiFi STA 모드 접속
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

// 구독 메시지 수신 시 호출: 페이로드 → 정수 → PWM 출력
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) { // 구독메시지 페이로드 출력
    Serial.print((char)payload[i]);
  }
  Serial.println();

  if((String)topic == inTopic) { // 구독 토픽확인
    String stringPayload="";
    for (int i = 0; i < length; i++) { // 구독메시지 페이로드 출력
      stringPayload += (char)payload[i];
    }
    int value= stringPayload.toInt(); // PWM 값을 정수로 변환
    analogWrite(ledPin, value); // PWM 값을 출력하여 LED 밝기 제어

    Serial.println("value : "+(String)value);
  }
}

// MQTT 브로커 재접속 후 토픽 구독
void reconnect() {

  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 램덤 숫자 추가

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
