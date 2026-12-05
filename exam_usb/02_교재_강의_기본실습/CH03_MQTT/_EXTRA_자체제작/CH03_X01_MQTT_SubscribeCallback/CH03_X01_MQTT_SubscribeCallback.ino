/*
 * ==================================================================
 * 코드명   : CH03_X01_MQTT_SubscribeCallback
 * 분류     : [자체] 보충 — MQTT 구독(subscribe) + 콜백(callback) 기본 패턴 (3장 교재·강의에는 구독 코드 없음)
 * 구현 기능: 토픽 2개 구독 → 메시지가 오면 callback()에서 payload(byte 배열)를 String으로 바꾸고 trim,
 *            토픽별로 분기 처리:
 *              nodeMCU/LED : "1"/"ON" → 온보드 LED 켬, "0"/"OFF" → 끔, 그 외 → 오류 응답
 *              nodeMCU/Msg : 받은 문자열을 시리얼에 출력하고 길이 응답
 *            처리 결과는 nodeMCU/Status 로 발행. 시리얼에 입력한 줄은 nodeMCU/Msg 로 발행(자기 자신도 수신 확인)
 *            ※ 연결이 끊겼다 다시 붙으면 구독도 사라지므로 reconnect() 안에서 subscribe 해야 함
 * 장/주차  : 3장 MQTT / 3주 (4장 실험 4-6 callback 구조와 같은 방식)
 * 출처     : 자체 제작 (기반: CH03_01 mqttText 구조 + 강의 p.34 / 교재 p.88 setCallback·콜백 원형,
 *            콜백 코드 형태는 original_code/CH04/CH04-06_MQTT_LED_book.txt 참고)
 * 준비 부품: NodeMCU 1, 인터넷 되는 WiFi 공유기, (확인용) MQTT Dashboard / MQTTBox / IoT MQTT Panel
 * 라이브러리: ESP8266WiFi (코어 내장), PubSubClient (Nick O'Leary)
 * 핀 연결  : 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: (앱에서) nodeMCU/LED ← 1   /  nodeMCU/Msg ← hello   /  (시리얼) hi there
 * 예상 출력: Message arrived [nodeMCU/LED] 1 → LED ON / Publish [nodeMCU/Status] LED=ON
 * 인터넷   : 필요 — 시험장 실행 불가
 *            → 오프라인 대체(검수 수정: 참조 추가): 콜백 분기 로직 = ../../CH04_DigitalOutput/CH04_03_SerialLEDCtrl (시리얼 명령), 보드 간 = ../../CH14_LoRa/CH14_06_LoRa_BiDir_Gateway
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽 (공용 브로커라 고유 이름 권장, 예: 학번/LED)
 *            [시험 수정 구간: 수신 처리] 검색 → 토픽별 동작
 * 원본 대비: 해당 없음(자체 제작). 콜백 원형은 실제 PubSubClient 원형 void callback(char* topic, byte* payload, unsigned int length)
 *            사용 (강의/교재 표의 "const char[] topic" 표기는 C++ 문법상 그대로 쓸 수 없음).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";           // WiFi 네트워크 이름
const char* password = "your_password";   // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커 (또는 "mqtt-dashboard.com")

// 토픽설정------------------------
const char* inTopicLED  = "nodeMCU/LED";     // 구독 토픽 1 (LED 제어)
const char* inTopicMsg  = "nodeMCU/Msg";     // 구독 토픽 2 (문자 수신)
const char* outTopicStatus = "nodeMCU/Status"; // 발행 토픽 (처리 결과)
#define LED_PIN LED_BUILTIN                  // 온보드 LED (부논리)
// ===== [수정 구간 끝] =====

WiFiClient espClient;            // 네트워크 클라이언트
PubSubClient client(espClient);  // MQTT 클라이언트 인스턴스

// 1회 실행: 핀, WiFi, 브로커, 콜백 등록
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);          // LED 끔
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
  client.setCallback(callback);         // 구독 메시지가 오면 호출될 함수 지정
}

// 무한 반복: 연결 유지 + 수신 처리 + 시리얼 입력 발행
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();   // 이 함수가 불려야 callback() 이 실행됨 → loop 안에서 delay 길게 쓰지 말 것

  if (Serial.available()) {             // 시리얼 입력 → nodeMCU/Msg 로 발행
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) publishMessage(inTopicMsg, line);
  }
}

// 토픽과 String 메시지를 받아 발행
void publishMessage(const char* topic, String message) {
  Serial.println("Publish [" + String(topic) + "] " + message);
  client.publish(topic, message.c_str());   // String → const char*
}

// 구독 메시지 수신 시 자동 호출: payload → String 변환 후 토픽별 처리
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {   // payload 는 널 문자로 끝나지 않으므로 length 만큼만
    msg += (char)payload[i];
  }
  msg.trim();
  String topicStr = String(topic);

  Serial.print("Message arrived [");
  Serial.print(topicStr);
  Serial.print("] ");
  Serial.println(msg);

  // ===== [시험 수정 구간: 수신 처리] =====
  if (topicStr == inTopicLED) {
    String v = msg; v.toUpperCase();
    if (v == "1" || v == "ON") {
      digitalWrite(LED_PIN, LOW);
      Serial.println(" → LED ON");
      publishMessage(outTopicStatus, "LED=ON");
    } else if (v == "0" || v == "OFF") {
      digitalWrite(LED_PIN, HIGH);
      Serial.println(" → LED OFF");
      publishMessage(outTopicStatus, "LED=OFF");
    } else {
      publishMessage(outTopicStatus, "ERROR: LED payload must be 1/0/ON/OFF");
    }
  }
  else if (topicStr == inTopicMsg) {
    publishMessage(outTopicStatus, "MSG len=" + String(msg.length()));
  }
  // ===== [수신 처리 끝] =====
}

// WiFi STA 모드로 AP에 접속하고 IP 출력
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// 브로커 연결 + 구독 등록 (재연결 때마다 다시 구독)
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopicLED);   // 구독할 토픽 지정 (와일드카드 예: "nodeMCU/#")
      client.subscribe(inTopicMsg);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());   // -4~5 (CH03 보고서 state 표 참고)
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}
