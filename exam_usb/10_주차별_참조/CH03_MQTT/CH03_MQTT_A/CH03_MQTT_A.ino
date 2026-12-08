// ============================================================
// CH03 / 패턴 A — 2초마다 메시지를 브로커에 발행
// [키워드] MQTT, 주기 발행
// [동작] 연결 유지 → 시간 확인 → publish
// [배선] USB; AP/브로커 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: MQTT_Common.h에서 ssid/password/mqttServer 수정 후 업로드
// 결과: 2초마다 토픽에 메시지 발행, 시리얼에 "[발행]" 출력
// [공통] MQTT_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; SSID/암호/브로커는 헤더 수정, 계산기 토픽은 패턴 상단 수정.
// [구성] INCLUDE: "MQTT_Common.h"
// GLOBAL: msgCount, lastPublish
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); setup_wifi(); client.setServer(mqttServer, mqttPort); client.setKeepAlive(20)
// LOOP: 연결 유지 → 시간 확인 → publish (해당 조건문과 처리 부분 복사).
// [수정] 토픽/브로커/주기/메시지 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "MQTT_Common.h"


// ===== [2. GLOBAL] =====
int msgCount = 0;
unsigned long lastPublish = 0;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setKeepAlive(20);
  Serial.println("MQTT 발행 시작 (2초 주기)");
}


// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) reconnect();
  client.loop();  // ★ 반드시 호출

  unsigned long now = millis();
  if (now - lastPublish > 2000) {
    lastPublish = now;
    msgCount++;
    // ===== [시험 수정 구간: 발행 메시지 내용] =====
    String msg = "hello world " + String(msgCount);
    // ===== [수정 구간 끝] =====
    publishMessage(pubTopic, msg);
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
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

int msgCount = 0;
unsigned long lastPublish = 0;

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setKeepAlive(20);
  Serial.println("MQTT 발행 시작 (2초 주기)");
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();  // ★ 반드시 호출

  unsigned long now = millis();
  if (now - lastPublish > 2000) {
    lastPublish = now;
    msgCount++;
    // ===== [시험 수정 구간: 발행 메시지 내용] =====
    String msg = "hello world " + String(msgCount);
    // ===== [수정 구간 끝] =====
    publishMessage(pubTopic, msg);
  }
}

*/
