// ============================================================
// CH03 / 패턴 C_A — A에서 식을 발행하고 B 결과를 출력
// [키워드] MQTT, 계산기, 식 전송
// [동작] 입력 → 발행 → callback 결과 출력
// [배선] USB; AP/브로커 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 2개 (업로드 파일: 이 파일 / 보드B에: CH03_MQTT_C_B)
// 시리얼: 115200 / New line
// 조작: MQTT_Common.h 수정 후 업로드 → 시리얼 모니터에 계산식 입력 (예: 12+34)
// 결과: B 보드에서 계산 후 결과 발행, 이 보드 시리얼에 결과 출력
// [공통] MQTT_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; SSID/암호/브로커는 헤더 수정, 계산기 토픽은 패턴 상단 수정.
// [구성] INCLUDE: "MQTT_Common.h"
// GLOBAL: MQTT_PUB_TOPIC, MQTT_SUB_TOPIC
// FUNCTION: callback
// SETUP: Serial.begin(115200); setup_wifi(); client.setServer(mqttServer, mqttPort); client.setCallback(callback)
// LOOP: 입력 → 발행 → callback 결과 출력 (해당 조건문과 처리 부분 복사).
// [수정] B와 발행/구독 토픽 반대로 설정. 상대 C_B.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MQTT_PUB_TOPIC "nodeMCU/calc/input" // [수정]
#define MQTT_SUB_TOPIC "nodeMCU/calc/result" // [수정]

// ===== [1. INCLUDE] =====
#include "MQTT_Common.h"


// ===== [3. FUNCTION] =====
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("결과 수신: " + msg);
  if (msg.startsWith("RES=")) Serial.println("= " + msg.substring(4));
  else if (msg.startsWith("ERR=")) Serial.println("오류: " + msg.substring(4));
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
  Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2)");
}

// ---- A보드 loop: 모니터 한 줄 → 발행 ----

// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) { reconnect(); client.subscribe(subTopic); }
  client.loop();
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) publishMessage(pubTopic, expr);
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MQTT_PUB_TOPIC "nodeMCU/calc/input" // [수정]
#define MQTT_SUB_TOPIC "nodeMCU/calc/result" // [수정]
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid       = "YOUR_SSID";
const char* password   = "YOUR_PASS";
const char* mqttServer = "test.mosquitto.org";
const int   mqttPort   = 1883;
// 발행/구독 토픽
#ifndef MQTT_PUB_TOPIC
#define MQTT_PUB_TOPIC "nodeMCU/msg"
#endif
const char* pubTopic = MQTT_PUB_TOPIC;
#ifndef MQTT_SUB_TOPIC
#define MQTT_SUB_TOPIC "nodeMCU/cmd"
#endif
const char* subTopic = MQTT_SUB_TOPIC;
// ===== [수정 구간 끝] =====

WiFiClient   espClient;
PubSubClient client(espClient);

// WiFi 연결
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("WiFi 연결 중: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi 연결됨. IP: ");
  Serial.println(WiFi.localIP());
}

// MQTT 재연결 (기본 — Will 없음)
void reconnect() {
  while (!client.connected()) {
    Serial.print("MQTT 연결 시도...");
    // ===== [시험 수정 구간: 클라이언트 ID] =====
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);
    // ===== [수정 구간 끝] =====
    if (client.connect(clientId.c_str())) {
      Serial.println("연결 성공!");
      client.subscribe(subTopic);  // 구독 등록 (필요 시)
    } else {
      Serial.print("실패, rc=");
      Serial.print(client.state());
      Serial.println(" 5초 후 재시도");
      delay(5000);
    }
  }
}

// 메시지 발행 (char* 변환 포함)
void publishMessage(const char* topic, String payload) {
  char buf[128];
  payload.toCharArray(buf, payload.length() + 1);
  client.publish(topic, buf);
  Serial.println("발행 [" + String(topic) + "]: " + payload);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("결과 수신: " + msg);
  if (msg.startsWith("RES=")) Serial.println("= " + msg.substring(4));
  else if (msg.startsWith("ERR=")) Serial.println("오류: " + msg.substring(4));
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
  Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2)");
}

// ---- A보드 loop: 모니터 한 줄 → 발행 ----
void loop() {
  if (!client.connected()) { reconnect(); client.subscribe(subTopic); }
  client.loop();
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) publishMessage(pubTopic, expr);
  }
}


*/
