/*
 * ==================================================================
 * 코드명   : CH03_X02_MQTT_Calc_A_Requester
 * 분류     : [자체] 보충 — MQTT 2보드 계산기 A보드(요청 측) (작년 기출 유형 대비)
 * 구현 기능: 시리얼 모니터에 식 입력(예: 12+34) → 토픽 calc/req 로 발행
 *            → B보드(CH03_X03)가 계산해 calc/res 로 발행 → A가 구독해서 시리얼에 "결과: 12+34=46" 출력
 *            RESP_TIMEOUT 안에 응답이 없으면 "응답 없음" 출력 (B보드 꺼짐/토픽 불일치 확인용)
 * 장/주차  : 3장 MQTT 응용 / 3주
 * 출처     : 자체 제작 (기반: CH03_01 구조 + CH03_X01 콜백 패턴)
 * 준비 부품: NodeMCU 2 (A=이 스케치, B=CH03_X03), 인터넷 되는 WiFi 공유기
 * 라이브러리: ESP8266WiFi (코어 내장), PubSubClient (Nick O'Leary)
 * 핀 연결  : 없음 (온보드 LED D4: 응답 기다리는 동안 켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 12+34   /  7/0   /  -3.5*2   /  abc
 * 예상 출력: 요청 발행 [calc/req] 12+34 / 결과: 12+34=46 / 결과: ERROR: divide by zero / 결과: -3.5*2=-7
 * 인터넷   : 필요 — 시험장 실행 불가 (인터넷 없으면 계산 부분만 CH01_X06_Calculator 로 연습)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽(A·B 똑같이!), 응답 대기 시간
 *            공용 브로커라 다른 조와 겹치지 않게 토픽 앞에 고유 이름 권장 (예: "kt2026_07/calc/req")
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";
const char* password = "your_password";
const char* mqtt_server = "test.mosquitto.org";

const char* reqTopic = "calc/req";   // A → B : 계산식 (B의 구독 토픽과 같아야 함)
const char* resTopic = "calc/res";   // B → A : 결과   (B의 발행 토픽과 같아야 함)
const unsigned long RESP_TIMEOUT = 5000;   // 응답 대기 시간(ms)
#define LED_PIN LED_BUILTIN
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient);

bool waiting = false;          // 응답 기다리는 중인지
unsigned long reqTime = 0;     // 요청 보낸 시각

// 1회 실행: WiFi, 브로커, 콜백
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  Serial.println("계산식을 입력하세요 (예: 12+34)");
}

// 무한 반복: 연결 유지, 시리얼 식 → 발행, 응답 타임아웃 검사
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();                       // '\r' 제거
    if (expr.length() > 0) {
      Serial.println("요청 발행 [" + String(reqTopic) + "] " + expr);
      client.publish(reqTopic, expr.c_str());
      waiting = true;
      reqTime = millis();
      digitalWrite(LED_PIN, LOW);      // 대기 표시
    }
  }

  if (waiting && millis() - reqTime > RESP_TIMEOUT) {
    Serial.println("응답 없음 (B보드 실행 여부, 토픽 이름 확인)");
    waiting = false;
    digitalWrite(LED_PIN, HIGH);
  }
}

// 결과 토픽 수신 시 호출: payload → String → 출력
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();

  if (String(topic) == resTopic) {
    Serial.println("결과: " + msg);
    waiting = false;
    digitalWrite(LED_PIN, HIGH);
  }
}

// WiFi STA 모드 접속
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

// 브로커 연결 + 결과 토픽 구독
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "CalcA-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(resTopic);     // 결과 토픽 구독
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}
