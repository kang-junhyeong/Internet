// ================================================================
// CH03 MQTT — 주차별 종합 참조
// 코드명   : CH03_MQTT
// 기능     : MQTT 발행/구독/콜백/Will 메시지 패턴 모음
// 장·주차  : 3장 (MQTT 통신)
// 출처     : 교재 3장 / CH03_02_mqttTextWill 패턴 기반
// 부품     : ESP8266 NodeMCU, (외부 LED D5, RGB D1/D2/D3 — 선택)
// 라이브러리: ESP8266WiFi.h, PubSubClient.h
// 핀       : 외부 LED D5(GPIO14), RGB R=D1(5) G=D2(4) B=D3(0)
// 시리얼   : 115200 bps
// 인터넷   : ★ 인터넷 의존 — 시험장에서 WiFi/MQTT 사용 불가 (참고용)
// 입력 예시: 없음(자동 발행) / 패턴B: 토픽 구독 후 "LED ON" 수신
// 예상 출력: "발행: hello world 1", "발행: hello world 2", ...
// 수정할 부분: ssid, password, mqttServer, topic
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ----------------------------------------------------------------
// [필기] MQTT 핵심 개념
// ----------------------------------------------------------------
// MQTT = Message Queuing Telemetry Transport
//   - 경량 발행(Publish)/구독(Subscribe) 메시징 프로토콜
//   - 브로커(Broker)가 중개: 클라이언트끼리 직접 통신 안 함
//   - 브로커 예: test.mosquitto.org:1883, broker.hivemq.com:1883
//   - 토픽(Topic): 계층 구조 "aaa/bbb/ccc" (슬래시로 구분)
//   - QoS 0=최대한번 / QoS 1=최소한번 / QoS 2=정확히한번
//   - Retain: 브로커가 마지막 메시지 보관 → 신규 구독자에게 즉시 전달
//
// 라이브러리: ESP8266WiFi.h + PubSubClient.h
//   - WiFiClient espClient;
//   - PubSubClient client(espClient);
//
// 주요 API:
//   client.setServer(server, 1883)      → 브로커 등록
//   client.connect(id)                  → 연결 (id는 고유해야 함)
//   client.connect(id,will_t,qos,ret,msg) → Will 메시지 포함 연결
//   client.publish(topic, payload)      → 발행 (payload는 char* 사용)
//   client.subscribe(topic)             → 구독 등록
//   client.loop()                       → 수신 처리 + 연결 유지 ★ 반드시 호출
//   client.setCallback(callback)        → 수신 콜백 등록
//   client.setKeepAlive(20)             → Keep Alive 20초
//   client.connected()                  → 연결 상태 확인 (bool)
//   client.disconnect()                 → 연결 해제
//
// 클라이언트 ID: 중복 방지 → 랜덤 생성 권장
//   "ESP8266Client-" + String(random(0xffff), HEX)
//
// 콜백 시그니처:
//   void callback(char* topic, byte* payload, unsigned int length)
//   payload는 null 종단 없음 → loop로 String 변환 후 사용
//
// Will 메시지: 비정상 종료 시 브로커가 대신 발행
//   client.connect(id, willTopic, qos, retain, willMessage)
//
// publish payload: char* 필요 → String.c_str() 또는 toCharArray()
//   String msg = "hello";
//   client.publish(topic, msg.c_str());          // c_str() 방법
//   char buf[50]; msg.toCharArray(buf, 51);       // toCharArray 방법
//   client.publish(topic, buf);
//
// 주의: 시험장은 인터넷 불가 → MQTT 실행 불가 (참고·학습용)
// ----------------------------------------------------------------


// ================================================================
//  공통 블록 — 모든 MQTT 스케치 맨 위에 복사
// ================================================================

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
//  외부 LED: D5(GPIO14) / RGB: R=D1(5) G=D2(4) B=D3(0)
//  시리얼: 115200
// ================================================================
/*
// ===== [시험 수정 구간: 핀/토픽] =====
#define ledPin 14   // D5
#define PIN_R   5   // D1
#define PIN_G   4   // D2
#define PIN_B   0   // D3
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
