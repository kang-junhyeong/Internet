/*
 * ==================================================================
 * 코드명   : T08_A_MQTT_Original
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 8주(2) "MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어" (원문 그대로 MQTT판)
 * 구현 기능: 앱 Color Picker(RGB 포맷)가 nodeMCU/colorPicker 로 보내는 "rgba(rrr, ggg, bbb, 1)" 문자열을
 *            파싱해 R,G,B(0~255)를 PWM(analogWrite)으로 출력. ggg·bbb 앞 공백은 toInt()/trim()으로 처리,
 *            마지막 알파값(1)은 무시. analogWriteRange(255) 로 0~255 그대로 사용(교수님 7주차 추가 자료 방식).
 * 장/주차  : 7장 아날로그 출력(PWM) + 3장 MQTT / 과제 8주(2)
 * 출처     : survey/TASKS.md 8.png, original_code/CH07/CH07-05_MQTT_PWM_LED_lec.txt(callback 구조),
 *            CH07/CH07-06_RGB_RandomColor_lec.txt(analogWriteRange(255), RGB analogWrite)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 스마트폰 MQTT 앱(Color Picker 판넬)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (출력 확인용)
 * 입력 예시: (앱 Color Picker) rgba(255, 128, 0, 1)
 * 예상 출력: Message arrived [nodeMCU/colorPicker] rgba(255, 128, 0, 1) → RGB : 255 128 0
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org 브로커)
 *            → 오프라인 대체(검수 수정: 참조 추가): T08_B_Serial (시리얼) / T08_C_LoRa_A_Gateway + T08_C_LoRa_B_EndNode (LoRa 2대)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 토픽, 핀, PWM_RANGE(255/1023), COMMON_ANODE
 * 원본 대비: 교수님 MQTT·PWM 구조 사용, rgba 파싱은 자체 작성
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";          // WiFi 네트워크 이름
const char* password = "your_password";  // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커

const char* inTopic = "nodeMCU/colorPicker"; // 구독 토픽 (앱 Color Picker)

const int rLedPin = 5; // D1 빨간색
const int gLedPin = 4; // D2 초록색
const int bLedPin = 0; // D3 파란색
const int PWM_RANGE = 255;          // 255: 받은 값 그대로 / 1023: map(0~255 → 0~1023) 후 출력
const boolean COMMON_ANODE = false; // 애노드 공통 RGB LED면 true (값 반전)
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

int rValue, gValue, bValue; // 파싱한 R, G, B (0~255)

// "rgba(rrr, ggg, bbb, 1)" → rValue/gValue/bValue. 괄호 없이 "r,g,b" 도 허용. 성공하면 true
boolean parseRGBA(String s) {
  s.trim();
  int open = s.indexOf('(');
  int close = s.indexOf(')');
  String inner;
  if (open >= 0 && close > open) inner = s.substring(open + 1, close); // 괄호 안만
  else if (open < 0) inner = s;                                       // "255,128,0" 형식
  else return false;

  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;            // R, G, B 최소 3개 필요
  int c3 = inner.indexOf(',', c2 + 1);           // 알파 앞 콤마 (없을 수도 있음)
  String rs = inner.substring(0, c1);
  String gs = inner.substring(c1 + 1, c2);
  String bs = (c3 > 0) ? inner.substring(c2 + 1, c3) : inner.substring(c2 + 1);
  rs.trim(); gs.trim(); bs.trim();               // ggg, bbb 앞 공백 제거
  if (rs.length() == 0 || gs.length() == 0 || bs.length() == 0) return false;

  rValue = constrain(rs.toInt(), 0, 255);         // 범위 밖 값 보정
  gValue = constrain(gs.toInt(), 0, 255);
  bValue = constrain(bs.toInt(), 0, 255);
  return true;
}

// 0~255 값을 PWM 출력 (PWM_RANGE·COMMON_ANODE 반영)
void writeRGB(int r, int g, int b) {
  r = map(r, 0, 255, 0, PWM_RANGE);
  g = map(g, 0, 255, 0, PWM_RANGE);
  b = map(b, 0, 255, 0, PWM_RANGE);
  if (COMMON_ANODE) { r = PWM_RANGE - r; g = PWM_RANGE - g; b = PWM_RANGE - b; }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}

void setup() {
  analogWriteRange(PWM_RANGE); // 코어 3.x 기본 255 → 명시
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writeRGB(0, 0, 0);           // 시작은 끄기
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 수신 메시지 처리 및 연결 유지
}

// ===== [시험 수정 구간: 명령 처리] =====
// Color Picker 메시지 수신 → 파싱 → RGB 출력
void callback(char* topic, byte* payload, unsigned int length) {
  String stringPayload = "";
  for (unsigned int i = 0; i < length; i++) {
    stringPayload += (char)payload[i];
  }
  Serial.println("Message arrived [" + String(topic) + "] " + stringPayload);

  if ((String)topic == inTopic) {
    if (parseRGBA(stringPayload)) {
      writeRGB(rValue, gValue, bValue);
      Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue));
    } else {
      Serial.println("형식 오류 — rgba(rrr, ggg, bbb, 1) 형식이어야 함");
    }
  }
}
// ===== [명령 처리 끝] =====

// WiFi 접속 (교수님 원본)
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

// MQTT 브로커 재접속 + 구독 (교수님 원본)
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}
