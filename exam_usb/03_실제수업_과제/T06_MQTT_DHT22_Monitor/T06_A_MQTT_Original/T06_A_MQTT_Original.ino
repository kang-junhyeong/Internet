/*
 * ==================================================================
 * 코드명   : T06_A_MQTT_Original
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 6주 "MQTT 통신을 활용한 DHT22 온습도센서 모니터링" (원문 그대로 MQTT판)
 * 구현 기능: 앱 Text Input 으로 nodeMCU/sensorCmd 에 명령 전송 →
 *              dhtTemp     : DHT22 온도만 nodeMCU/dht22/Temp 로 발행 (Gauge 1)
 *              dhtHumi     : DHT22 습도만 nodeMCU/dht22/Humi 로 발행 (Gauge 2)
 *              dhtTempHumi : 온도·습도 둘 다 각 토픽으로 발행 (Gauge 1, 2)
 *              tmp36Temp   : TMP36 온도를 nodeMCU/tmp36/Temp 로 발행 (Gauge 3)
 *            ※ 원문은 tmp36Temp도 "온도 값과 습도 값"이라고 적혀 있음(복사 오류 추정).
 *              TMP36_LITERAL=true 로 바꾸면 원문 글자 그대로 TMP36 온도 + DHT22 습도까지 발행.
 * 장/주차  : 6장 아날로그 입력 + 3장 MQTT / 과제 6주
 * 출처     : survey/TASKS.md 6.png, original_code/CH06/CH06-06_MQTT_TMP36_lec.txt(토픽·변환식),
 *            CH06/CH06-04_DHT22_SerialMonitor_book.txt(DHT 읽기·NaN 처리), CH07/CH07-05(callback 문자열화)
 * 준비 부품: NodeMCU 1, DHT22 1(+10kΩ 풀업, 모듈형은 불필요), TMP36 1, 스마트폰 MQTT 앱
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / TMP36 1번-3V3, 2번(Vout)-A0, 3번-GND
 * 시리얼   : 115200 bps (출력 확인용)
 * 입력 예시: (앱 Text Input) dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp
 * 예상 출력: Message arrived [nodeMCU/sensorCmd] dhtTempHumi → DHT22 Temperature: 24.50 *C, Humidity: 40.10 %
 *            → Publish [nodeMCU/dht22/Temp] 24.50 → Publish [nodeMCU/dht22/Humi] 40.10
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org 브로커)
 *            → 오프라인 대체(검수 수정: 참조 추가): T06_B_Serial (시리얼) / T06_C_LoRa_A_Gateway + T06_C_LoRa_B_EndNode (LoRa 2대)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 토픽, DHT 핀/타입, 명령 문자열, TMP36_LITERAL, VREF
 * 원본 대비: 교수님 MQTT·TMP36·DHT 코드 조합, 명령 분기는 자체 작성
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include "DHT.h"         // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";          // WiFi 네트워크 이름
const char* password = "your_password";  // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커

const char* inTopic = "nodeMCU/sensorCmd";            // 구독: 앱 Text Input 명령
const char* outTopicDhtTemp = "nodeMCU/dht22/Temp";   // 발행: Gauge 1 (DHT22 온도)
const char* outTopicDhtHumi = "nodeMCU/dht22/Humi";   // 발행: Gauge 2 (DHT22 습도)
const char* outTopicTmp36Temp = "nodeMCU/tmp36/Temp"; // 발행: Gauge 3 (TMP36 온도)

const int DHTPin = 13;       // D7 DHT 센서 핀
#define DHTType DHT22        // DHT 타입 (DHT11이면 DHT11)
const int tmp36TempPin = A0; // TMP36 아날로그 입력
const float VREF = 3.3;      // TMP36 환산 기준전압 (교수님 코드 3.3/1023.0)

const String CMD_DHT_TEMP = "dhtTemp";
const String CMD_DHT_HUMI = "dhtHumi";
const String CMD_DHT_TEMPHUMI = "dhtTempHumi";
const String CMD_TMP36_TEMP = "tmp36Temp";
const boolean TMP36_LITERAL = false; // true: 원문 글자 그대로 tmp36Temp 때 DHT 습도도 함께 발행
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
char publishPayload[50]; // 발행 메시지 페이로드

void setup() {
  Serial.begin(115200); // 통신속도 설정
  dht.begin();          // DHT 센서 초기화
  setup_wifi();         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback);        // 구독 메시지 수신 시 호출될 함수
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 수신 메시지 처리 및 연결 유지
}

// TMP36 온도 읽기 (교수님 변환식: 10mV/℃, 0.5V 오프셋)
float readTmp36() {
  int getTempC = analogRead(tmp36TempPin); // AD값 읽음 (0~1023)
  float voltage = getTempC * VREF / 1023.0; // V 단위로 환산
  return voltage * 100 - 50;                // 온도로 환산
}

// ===== [시험 수정 구간: 명령 처리] =====
// 명령에 따라 측정 후 해당 Gauge 토픽으로 발행
void processCommand(String cmd) {
  if (cmd == CMD_TMP36_TEMP) {
    float tempC = readTmp36();
    Serial.println("TMP36 Temperature : " + String(tempC) + " C");
    publishMessage(outTopicTmp36Temp, String(tempC));
    if (!TMP36_LITERAL) return;          // 기본: TMP36 온도만
  }

  boolean wantT = (cmd == CMD_DHT_TEMP || cmd == CMD_DHT_TEMPHUMI);
  boolean wantH = (cmd == CMD_DHT_HUMI || cmd == CMD_DHT_TEMPHUMI || cmd == CMD_TMP36_TEMP);
  if (!wantT && !wantH) {
    Serial.println("알 수 없는 명령 (dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp)");
    return;
  }

  float h = dht.readHumidity();    // 습도 읽기
  float t = dht.readTemperature(); // 온도 읽기
  if (isnan(h) || isnan(t)) {      // 읽기 실패 확인
    Serial.println("DHT 센서 읽기 실패 !");
    return;
  }
  if (wantT) {
    Serial.println("DHT22 Temperature: " + String(t) + " *C");
    publishMessage(outTopicDhtTemp, String(t));
  }
  if (wantH) {
    Serial.println("DHT22 Humidity: " + String(h) + " %");
    publishMessage(outTopicDhtHumi, String(h));
  }
}
// ===== [명령 처리 끝] =====

// 구독 메시지 수신 시 호출 (페이로드를 문자열로 바꿔 명령 처리)
void callback(char* topic, byte* payload, unsigned int length) {
  String stringPayload = "";
  for (unsigned int i = 0; i < length; i++) {
    stringPayload += (char)payload[i];
  }
  stringPayload.trim();
  Serial.println("Message arrived [" + String(topic) + "] " + stringPayload);
  if ((String)topic == inTopic) processCommand(stringPayload);
}

// WiFi 접속 (교수님 원본)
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

// MQTT 브로커 재접속 + 구독 (교수님 원본)
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic); // 구독할 토픽 지정
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// 토픽 발행 (교수님 원본 publishMessage)
void publishMessage(const char* topic, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish [" + String(topic) + "] ");
  Serial.println(publishPayload);
  client.publish(topic, publishPayload);
}
