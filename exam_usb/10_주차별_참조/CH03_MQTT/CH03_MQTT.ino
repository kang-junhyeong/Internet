// ============================================================
// [코드명] CH03_MQTT
// [패턴] 통합 참조본 — MQTT 주기 발행 (패턴 A 활성)
// [키워드] MQTT, 주기 발행, 구독, callback, 계산기, Will
// [동작] WiFi 연결 → MQTT 연결 유지 → 2초마다 pubTopic에 발행
// [물리적 배선] USB만 (WiFi 내장)
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: 주기 발행   → CH03_MQTT_A/CH03_MQTT_A.ino
//   B: 구독+RGB    → CH03_MQTT_B/CH03_MQTT_B.ino
//   C_A: 계산기 A  → CH03_MQTT_C_A/CH03_MQTT_C_A.ino
//   C_B: 계산기 B  → CH03_MQTT_C_B/CH03_MQTT_C_B.ino
//   D: Will        → CH03_MQTT_D/CH03_MQTT_D.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// [주의] 시험장 불가 — 인터넷(WiFi + MQTT 브로커) 필요
// ============================================================

// ===== [1. INCLUDE] =====
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [2. GLOBAL] =====

// ===== [시험 수정 구간] =====
const char* ssid       = "YOUR_SSID";
const char* password   = "YOUR_PASS";
const char* mqttServer = "test.mosquitto.org";
const int   mqttPort   = 1883;
const char* pubTopic   = "nodeMCU/msg";
const char* subTopic   = "nodeMCU/cmd";
// ===== [수정 구간 끝] =====

WiFiClient   espClient;
PubSubClient client(espClient);

// ===== [3. FUNCTION] =====

// [공통] WiFi 연결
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

// [공통] MQTT 재연결
void reconnect() {
  while (!client.connected()) {
    Serial.print("MQTT 연결 시도...");
    // ===== [시험 수정 구간: 클라이언트 ID] =====
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);
    // ===== [수정 구간 끝] =====
    if (client.connect(clientId.c_str())) {
      Serial.println("연결 성공!");
      client.subscribe(subTopic);
    } else {
      Serial.print("실패, rc=");
      Serial.print(client.state());
      Serial.println(" 5초 후 재시도");
      delay(5000);
    }
  }
}

// [공통] MQTT 발행
void publishMessage(const char* topic, String payload) {
  char buf[128];
  payload.toCharArray(buf, payload.length() + 1);
  client.publish(topic, buf);
  Serial.println("발행 [" + String(topic) + "]: " + payload);
}

// ===== [4. SETUP] =====
int msgCount = 0;
unsigned long lastPublish = 0;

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
