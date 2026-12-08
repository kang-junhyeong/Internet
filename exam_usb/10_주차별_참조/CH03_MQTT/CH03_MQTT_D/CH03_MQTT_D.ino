// ============================================================
// CH03 / 패턴 D — Will 등록 후 연결 상태 메시지 발행
// [키워드] MQTT, Will, 비정상 종료
// [동작] Will 연결 → 연결 유지 → 주기 발행
// [배선] USB; AP/브로커 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: MQTT_Common.h 수정 후 업로드 → 전원 차단 시 Will 메시지 발행
// 결과: 연결 시 "ONLINE" 발행, 비정상 종료 시 Will 메시지 자동 발행
// [공통] MQTT_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; SSID/암호/브로커는 헤더 수정, 계산기 토픽은 패턴 상단 수정.
// [구성] INCLUDE: "MQTT_Common.h"
// GLOBAL: willTopic, willMsg, willQos, willRetain
// FUNCTION: reconnect_will
// SETUP: Serial.begin(115200); setup_wifi(); client.setServer(mqttServer, mqttPort); client.setKeepAlive(20)
// LOOP: Will 연결 → 연결 유지 → 주기 발행 (해당 조건문과 처리 부분 복사).
// [수정] Will 토픽/내용/QoS/retain, 주기 수정.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "MQTT_Common.h"

// ===== [시험 수정 구간: Will 토픽/메시지] =====

// ===== [2. GLOBAL] =====
const char* willTopic  = "nodeMCU/status";
const char* willMsg    = "offline";
const int   willQos    = 0;
const bool  willRetain = true;
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
void reconnect_will() {
  while (!client.connected()) {
    Serial.print("MQTT 연결 시도 (Will 포함)...");
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);

    // ===== [시험 수정 구간: Will 메시지 포함 연결] =====
    if (client.connect(clientId.c_str(),
                       willTopic, willQos, willRetain, willMsg)) {
    // ===== [수정 구간 끝] =====
      Serial.println("연결 성공!");
      // 접속 성공 → "online" 상태 발행
      client.publish(willTopic, "online", true);
      client.subscribe(subTopic);
    } else {
      Serial.print("실패, rc=");
      Serial.print(client.state());
      Serial.println(" 5초 후 재시도");
      delay(5000);
    }
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setKeepAlive(20);
  Serial.println("Will 메시지 등록 패턴");
  Serial.println("willTopic: " + String(willTopic) + " willMsg: " + String(willMsg));
}


// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) reconnect_will();
  client.loop();

  // 2초마다 발행 예시
  static unsigned long last = 0;
  static int cnt = 0;
  if (millis() - last > 2000) {
    last = millis();
    cnt++;
    publishMessage(pubTopic, "ping " + String(cnt));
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

// ===== [시험 수정 구간: Will 토픽/메시지] =====
const char* willTopic  = "nodeMCU/status";
const char* willMsg    = "offline";
const int   willQos    = 0;
const bool  willRetain = true;
// ===== [수정 구간 끝] =====

void reconnect_will() {
  while (!client.connected()) {
    Serial.print("MQTT 연결 시도 (Will 포함)...");
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);

    // ===== [시험 수정 구간: Will 메시지 포함 연결] =====
    if (client.connect(clientId.c_str(),
                       willTopic, willQos, willRetain, willMsg)) {
    // ===== [수정 구간 끝] =====
      Serial.println("연결 성공!");
      // 접속 성공 → "online" 상태 발행
      client.publish(willTopic, "online", true);
      client.subscribe(subTopic);
    } else {
      Serial.print("실패, rc=");
      Serial.print(client.state());
      Serial.println(" 5초 후 재시도");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setKeepAlive(20);
  Serial.println("Will 메시지 등록 패턴");
  Serial.println("willTopic: " + String(willTopic) + " willMsg: " + String(willMsg));
}

void loop() {
  if (!client.connected()) reconnect_will();
  client.loop();

  // 2초마다 발행 예시
  static unsigned long last = 0;
  static int cnt = 0;
  if (millis() - last > 2000) {
    last = millis();
    cnt++;
    publishMessage(pubTopic, "ping " + String(cnt));
  }
}

*/
