// ============================================================
// CH03 / 패턴 B — 구독 메시지로 LED 또는 RGB 제어
// [키워드] MQTT, 구독, LED, RGB
// [동작] 구독 → callback → 명령 분기 → 출력
// [배선] LED D5; RGB R=D7 G=D8 B=D0 각각 저항, 공통 GND
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: MQTT_Common.h 수정 후 업로드 → MQTT 클라이언트로 토픽에 "LED ON" / "RGB 255,0,0" 등 발행
// 결과: LED D5 ON/OFF, RGB 색상 변경
// [공통] MQTT_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; SSID/암호/브로커는 헤더 수정, 계산기 토픽은 패턴 상단 수정.
// [구성] INCLUDE: "MQTT_Common.h"
// GLOBAL: ledPin, PIN_R, PIN_G, PIN_B
// FUNCTION: callback
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT); setup_wifi(); client.setServer(mqttServer, mqttPort); client.setCallback(callback); client.setKeepAlive(20)
// LOOP: 구독 → callback → 명령 분기 → 출력 (해당 조건문과 처리 부분 복사).
// [수정] 토픽과 callback 분기 변경; PWM 범위 확인.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
#include "MQTT_Common.h"

// ===== [시험 수정 구간: 핀/토픽] =====

// ===== [2. GLOBAL] =====
#define ledPin 14   // D5
#define PIN_R  13   // D7 (GPIO13)
#define PIN_G  15   // D8 (GPIO15)
#define PIN_B  16   // D0 (GPIO16)
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("수신: " + String(topic) + " → " + msg);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (msg == "LED ON") {
    digitalWrite(ledPin, HIGH);
    Serial.println("LED 켜짐");
  } else if (msg == "LED OFF") {
    digitalWrite(ledPin, LOW);
    Serial.println("LED 꺼짐");
  } else if (msg.startsWith("RGB ")) {
    // "RGB 255 0 128" 형식 파싱
    int s1 = msg.indexOf(' ');
    int s2 = msg.indexOf(' ', s1 + 1);
    int s3 = msg.indexOf(' ', s2 + 1);
    int r  = msg.substring(s1 + 1, s2).toInt();
    int g  = msg.substring(s2 + 1, s3).toInt();
    int b  = msg.substring(s3 + 1).toInt();
    analogWrite(PIN_R, r);
    analogWrite(PIN_G, g);
    analogWrite(PIN_B, b);
    Serial.println("RGB 설정: R=" + String(r) + " G=" + String(g) + " B=" + String(b));
  }
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);

  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);   // ★ 콜백 등록
  client.setKeepAlive(20);
}


// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) {
    reconnect();
    client.subscribe(subTopic);   // 재연결 후 구독 재등록
  }
  client.loop();   // ★ 수신 처리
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

// ===== [시험 수정 구간: 핀/토픽] =====
#define ledPin 14   // D5
#define PIN_R  13   // D7 (GPIO13)
#define PIN_G  15   // D8 (GPIO15)
#define PIN_B  16   // D0 (GPIO16)
// ===== [수정 구간 끝] =====

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("수신: " + String(topic) + " → " + msg);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (msg == "LED ON") {
    digitalWrite(ledPin, HIGH);
    Serial.println("LED 켜짐");
  } else if (msg == "LED OFF") {
    digitalWrite(ledPin, LOW);
    Serial.println("LED 꺼짐");
  } else if (msg.startsWith("RGB ")) {
    // "RGB 255 0 128" 형식 파싱
    int s1 = msg.indexOf(' ');
    int s2 = msg.indexOf(' ', s1 + 1);
    int s3 = msg.indexOf(' ', s2 + 1);
    int r  = msg.substring(s1 + 1, s2).toInt();
    int g  = msg.substring(s2 + 1, s3).toInt();
    int b  = msg.substring(s3 + 1).toInt();
    analogWrite(PIN_R, r);
    analogWrite(PIN_G, g);
    analogWrite(PIN_B, b);
    Serial.println("RGB 설정: R=" + String(r) + " G=" + String(g) + " B=" + String(b));
  }
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);

  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);   // ★ 콜백 등록
  client.setKeepAlive(20);
}

void loop() {
  if (!client.connected()) {
    reconnect();
    client.subscribe(subTopic);   // 재연결 후 구독 재등록
  }
  client.loop();   // ★ 수신 처리
}

*/
