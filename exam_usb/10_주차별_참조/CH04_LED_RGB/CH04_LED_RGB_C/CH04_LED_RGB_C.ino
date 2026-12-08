// ============================================================
// CH04 / 패턴 C — MQTT 숫자로 RGB 색 변경
// [키워드] MQTT, RGB 구독
// [동작] 연결 → 구독 → callback → RGBLED_Display
// [배선] RGB D7/D8/D0(저항), 공통 GND; AP/브로커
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
// 조작: MQTT 클라이언트로 토픽에 "0"~"3" 발행
// 결과: RGB LED 색상 변경
// [공통] RGB_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "RGB_Common.h", <ESP8266WiFi.h>, <PubSubClient.h>
// GLOBAL: rLedPin, gLedPin, bLedPin, ssid, password, mqttServer, mqttPort, subTopic, espClient, client
// FUNCTION: callback
// SETUP: Serial.begin(115200); pinMode(rLedPin, OUTPUT); pinMode(gLedPin, OUTPUT); pinMode(bLedPin, OUTPUT); WiFi.begin(ssid, password); client.setServer(mqttServer, mqttPort); client.setCallback(callback)
// LOOP: 연결 → 구독 → callback → RGBLED_Display (해당 조건문과 처리 부분 복사).
// [수정] 토픽/색 매핑 변경. RGB 함수는 Common 참조.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define rLedPin 13 // [수정] R D7
#define gLedPin 15 // [수정] G D8
#define bLedPin 16 // [수정] B D0

// ===== [1. INCLUDE] =====
#include "RGB_Common.h"

// ★ 인터넷 의존 — 시험장에서 WiFi 없으면 사용 불가
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASS";
const char* mqttServer = "broker.hivemq.com";
const int   mqttPort   = 1883;
const char* subTopic   = "iot/rgb";
// ===== [수정 구간 끝] =====


WiFiClient   espClient;
PubSubClient client(espClient);

// RGBLED_Display() 함수 — 패턴 A와 동일하게 선언


// ===== [3. FUNCTION] =====
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("수신 토픽: " + String(topic) + "  페이로드: " + msg);
  int cmd = msg.toInt();
  RGBLED_Display(cmd);
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결됨");

  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}


// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) {
    while (!client.connect("ESP8266_RGB")) { delay(500); }
    client.subscribe(subTopic);
    Serial.println("MQTT 구독 완료: " + String(subTopic));
  }
  client.loop();
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define rLedPin 13 // [수정] R D7
#define gLedPin 15 // [수정] G D8
#define bLedPin 16 // [수정] B D0
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#ifndef rLedPin
#define rLedPin 13  // D7 (GPIO13)
#define gLedPin 15  // D8 (GPIO15)
#define bLedPin 16  // D0 (GPIO16)
#endif
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    case 4:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
      break;
    default:
      Serial.println("0~4 사이 숫자를 입력하세요");
      break;
  }
}

// ★ 인터넷 의존 — 시험장에서 WiFi 없으면 사용 불가
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASS";
const char* mqttServer = "broker.hivemq.com";
const int   mqttPort   = 1883;
const char* subTopic   = "iot/rgb";
// ===== [수정 구간 끝] =====


WiFiClient   espClient;
PubSubClient client(espClient);

// RGBLED_Display() 함수 — 패턴 A와 동일하게 선언

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("수신 토픽: " + String(topic) + "  페이로드: " + msg);
  int cmd = msg.toInt();
  RGBLED_Display(cmd);
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi 연결됨");

  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    while (!client.connect("ESP8266_RGB")) { delay(500); }
    client.subscribe(subTopic);
    Serial.println("MQTT 구독 완료: " + String(subTopic));
  }
  client.loop();
}

*/
