// ============================================================
// CH03 / 패턴 C_B — B가 받은 식을 계산하여 결과 발행
// [키워드] MQTT, 계산기, 계산 회신
// [동작] callback → calculate → 응답 발행
// [배선] USB; AP/브로커 필요
// [실행 방법]
// [시험장 불가] 인터넷(WiFi/MQTT 브로커) 필요
// 보드: 2개 (업로드 파일: 이 파일 / 보드A에: CH03_MQTT_C_A)
// 시리얼: 115200 / No line ending
// 조작: MQTT_Common.h 수정 후 업로드 → 보드 A에서 계산식 전송
// 결과: 수식 수신 → 계산 → 결과 발행 (시리얼에 "[계산]" 출력)
// [공통] MQTT_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; SSID/암호/브로커는 헤더 수정, 계산기 토픽은 패턴 상단 수정.
// [구성] INCLUDE: "MQTT_Common.h"
// GLOBAL: MQTT_PUB_TOPIC, MQTT_SUB_TOPIC, calcError
// FUNCTION: isOp, findOperator, calculate, callback
// SETUP: Serial.begin(115200); setup_wifi(); client.setServer(mqttServer, mqttPort); client.setCallback(callback)
// LOOP: callback → calculate → 응답 발행 (해당 조건문과 처리 부분 복사).
// [수정] A와 발행/구독 토픽 반대로 설정. 상대 C_A.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MQTT_PUB_TOPIC "nodeMCU/calc/result" // [수정]
#define MQTT_SUB_TOPIC "nodeMCU/calc/input" // [수정]

// ===== [1. INCLUDE] =====
#include "MQTT_Common.h"

// ----- 계산기 함수 (여기부터 복사) -----

// ===== [2. GLOBAL] =====
String calcError = "";


// ===== [3. FUNCTION] =====
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  double a = left.toDouble(), b = right.toDouble(), r = 0;
  if (op == '+')      r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  return (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
}
// ----- 계산기 함수 끝 -----

// ===== [시험 수정 구간: A보드/B보드 선택] =====
// --- A보드용 토픽 (식 전송, 결과 수신) ---
// const char* pubTopic = "nodeMCU/calc/input";
// const char* subTopic = "nodeMCU/calc/result";
//
// --- B보드용 토픽 (식 수신, 결과 발행) ---
// const char* pubTopic = "nodeMCU/calc/result";
// const char* subTopic = "nodeMCU/calc/input";
// ===== [수정 구간 끝] =====

// ---- B보드 콜백: 식 수신 → 계산 → 발행 ----
void callback(char* topic, byte* payload, unsigned int length) {
  String expr = "";
  for (unsigned int i = 0; i < length; i++) expr += (char)payload[i];
  Serial.println("수신 식: " + expr);
  String result = calculate(expr);
  String reply  = (calcError == "") ? "RES=" + result : "ERR=" + calcError;
  if (calcError == "") Serial.println("계산: " + expr + " = " + result);
  publishMessage(pubTopic, reply);
}

// ---- B보드 setup/loop: 구독만 하면 됨 ----

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
  Serial.println("계산 B보드 대기 중...");
}


// ===== [5. LOOP] =====
void loop() {
  if (!client.connected()) {
    reconnect();
    client.subscribe(subTopic);  // ★ 재연결 후 반드시 재구독
  }
  client.loop();
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MQTT_PUB_TOPIC "nodeMCU/calc/result" // [수정]
#define MQTT_SUB_TOPIC "nodeMCU/calc/input" // [수정]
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

// ----- 계산기 함수 (여기부터 복사) -----
String calcError = "";

bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  double a = left.toDouble(), b = right.toDouble(), r = 0;
  if (op == '+')      r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  return (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
}
// ----- 계산기 함수 끝 -----

// ===== [시험 수정 구간: A보드/B보드 선택] =====
// --- A보드용 토픽 (식 전송, 결과 수신) ---
// const char* pubTopic = "nodeMCU/calc/input";
// const char* subTopic = "nodeMCU/calc/result";
//
// --- B보드용 토픽 (식 수신, 결과 발행) ---
// const char* pubTopic = "nodeMCU/calc/result";
// const char* subTopic = "nodeMCU/calc/input";
// ===== [수정 구간 끝] =====

// ---- B보드 콜백: 식 수신 → 계산 → 발행 ----
void callback(char* topic, byte* payload, unsigned int length) {
  String expr = "";
  for (unsigned int i = 0; i < length; i++) expr += (char)payload[i];
  Serial.println("수신 식: " + expr);
  String result = calculate(expr);
  String reply  = (calcError == "") ? "RES=" + result : "ERR=" + calcError;
  if (calcError == "") Serial.println("계산: " + expr + " = " + result);
  publishMessage(pubTopic, reply);
}

// ---- B보드 setup/loop: 구독만 하면 됨 ----
void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
  Serial.println("계산 B보드 대기 중...");
}

void loop() {
  if (!client.connected()) {
    reconnect();
    client.subscribe(subTopic);  // ★ 재연결 후 반드시 재구독
  }
  client.loop();
}

*/
