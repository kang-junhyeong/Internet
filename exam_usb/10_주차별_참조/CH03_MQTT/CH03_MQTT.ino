// ============================================================
// CH03_MQTT — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: MQTT, 주기 발행 → CH03_MQTT_A/CH03_MQTT_A.ino
// B: MQTT, 구독, LED, RGB → CH03_MQTT_B/CH03_MQTT_B.ino
// C_A: MQTT, 계산기, 식 전송 → CH03_MQTT_C_A/CH03_MQTT_C_A.ino
// C_B: MQTT, 계산기, 계산 회신 → CH03_MQTT_C_B/CH03_MQTT_C_B.ino
// D: MQTT, Will, 비정상 종료 → CH03_MQTT_D/CH03_MQTT_D.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// [실행 방법] 각 패턴 폴더 참조 (CH03_MQTT_A / B / C_A / C_B / D)
// ============================================================

#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid       = "YOUR_SSID";
const char* password   = "YOUR_PASS";
const char* mqttServer = "test.mosquitto.org";
const int   mqttPort   = 1883;
// 발행/구독 토픽
const char* pubTopic   = "nodeMCU/msg";
const char* subTopic   = "nodeMCU/cmd";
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

// ================================================================
//  공통 블록 끝
// ================================================================


// ================================================================
//  패턴 A (메인, compilable) — MQTT 발행 (2초마다 "hello world N")
//  용도: 2초마다 카운트 메시지를 pubTopic에 발행
//  시리얼: 115200 / 모니터 줄끝: 아무거나
// ================================================================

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


// ================================================================
//  패턴 B — MQTT 구독 + 콜백으로 LED/RGB 제어
//  용도: subTopic 구독 → "LED ON/OFF" 명령으로 외부 LED 제어
//        "RGB 255 0 0" 형식으로 RGB 색 변경
//  외부 LED: D5(GPIO14) / RGB: R=D7(13) G=D8(15) B=D0(16)
//  시리얼: 115200
// ================================================================
/*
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


// ================================================================
//  패턴 C — MQTT 계산기 (A보드: 식 발행, B보드: 계산 후 결과 발행)
//  [선배 전언] 작년 기말 패턴: "MQTT 양방향 계산기 + LCD 출력"
//
//  A보드: pubTopic="nodeMCU/calc/input",  subTopic="nodeMCU/calc/result"
//  B보드: pubTopic="nodeMCU/calc/result", subTopic="nodeMCU/calc/input"
//
//  A보드: 모니터에 "12+34" 입력 → input 토픽 발행
//         result 토픽 수신 → 모니터 출력
//  B보드: input 토픽 수신 → calculate() 계산 → result 토픽 발행
//
//  메시지 형식: A→B 평문 "12+34"  /  B→A "RES=46" or "ERR=DIV0"
// ================================================================
/*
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

// ---- A보드 콜백: 결과 수신 출력 ----
// void callback(char* topic, byte* payload, unsigned int length) {
//   String msg = "";
//   for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
//   Serial.println("결과 수신: " + msg);
//   if (msg.startsWith("RES=")) Serial.println("= " + msg.substring(4));
//   else if (msg.startsWith("ERR=")) Serial.println("오류: " + msg.substring(4));
// }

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

// ---- A보드 setup: 모니터 입력 발행 ----
// void setup() {
//   Serial.begin(115200);
//   setup_wifi();
//   client.setServer(mqttServer, mqttPort);
//   client.setCallback(callback);
//   Serial.println("계산식 입력 (예: 12+34, 5*3, 10/2)");
// }

// ---- A보드 loop: 모니터 한 줄 → 발행 ----
// void loop() {
//   if (!client.connected()) { reconnect(); client.subscribe(subTopic); }
//   client.loop();
//   if (Serial.available()) {
//     String expr = Serial.readStringUntil('\n');
//     expr.trim();
//     if (expr.length() > 0) publishMessage(pubTopic, expr);
//   }
// }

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


// ================================================================
//  패턴 D — Will 메시지 등록 (reconnect에서 5인수 connect 버전)
//  용도: 비정상 종료 시 브로커가 willTopic에 willMsg 발행
//  connect 5인수: (clientId, willTopic, willQos, willRetain, willMessage)
// ================================================================
/*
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
