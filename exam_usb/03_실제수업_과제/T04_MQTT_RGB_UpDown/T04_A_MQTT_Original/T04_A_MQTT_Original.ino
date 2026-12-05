/*
 * ==================================================================
 * 코드명   : T04_A_MQTT_Original
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 4주(2) "MQTT 통신을 활용한 RGB LED 제어" (원문 그대로 MQTT판)
 * 구현 기능: MQTT 앱 Radio Buttons 에서 "Up" 을 보내면 끄기→빨간색→초록색→파란색→백색→끄기… 한 칸 앞으로,
 *            "Down" 을 보내면 한 칸 뒤로(끄기←빨간색←초록색←파란색←백색←끄기…).
 *            현재 색 이름을 nodeMCU/ledColor 로 발행 → 앱 Text Log 판넬에 표시.
 *            AUTO_MODE=true 로 바꾸면 "Up/Down = 방향 선택 후 1초마다 자동 순환" 해석으로 동작.
 * 장/주차  : 4장 디지털 출력 + 3장 MQTT / 과제 4주(2)
 * 출처     : survey/TASKS.md 4.png, original_code/CH04/CH04-07_MQTT_RGB_lec.txt(구조),
 *            CH05/CH05-07_Touch_MQTT_lec.txt(publishMessage, RGBLED_Display)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 스마트폰 MQTT 앱(IoT MQTT Panel 등)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (출력 확인용)
 * 입력 예시: (앱) 토픽 nodeMCU/rgbUpDown 에 Up / Down
 * 예상 출력: Message arrived [nodeMCU/rgbUpDown] Up → 빨간색 LED 켜기 → Publish message: 빨간색
 *            (앱 Text Log: 빨간색 → 초록색 → …)
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org 브로커)
 *            → 오프라인 대체(검수 수정: 참조 추가): T04_B_Serial (시리얼) / T04_C_LoRa_A_Gateway + T04_C_LoRa_B_EndNode (LoRa 2대)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 토픽, 핀, AUTO_MODE, AUTO_INTERVAL, 명령 문자열
 * 원본 대비: 교수님 MQTT 구조(setup_wifi/reconnect/callback/publishMessage) 사용, 과제 로직은 자체 작성
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";          // WiFi 네트워크 이름
const char* password = "your_password";  // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커

const char* inTopic = "nodeMCU/rgbUpDown";        // 구독 토픽 (앱 Radio Buttons → NodeMCU)
const char* outTopicLedColor = "nodeMCU/ledColor"; // 발행 토픽 (NodeMCU → 앱 Text Log)

const int rLedPin = 5; // D1 빨간색
const int gLedPin = 4; // D2 초록색
const int bLedPin = 0; // D3 파란색

const String CMD_UP = "Up";     // 대소문자 무시하고 비교
const String CMD_DOWN = "Down";

const boolean AUTO_MODE = false;          // false: 한 번 보낼 때 한 칸 / true: 방향만 정하고 자동 순환
const unsigned long AUTO_INTERVAL = 1000; // 자동 순환 간격(ms)
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수

String color[] = {"끄기", "빨간색", "초록색", "파란색", "백색"}; // 상태 0~4 색 이름
int colorIndex = 0;          // 현재 색 상태 (0 끄기, 1 빨강, 2 초록, 3 파랑, 4 백색)
int autoDir = 0;             // 자동 순환 방향 (+1 Up, -1 Down, 0 정지)
unsigned long lastTime = 0;  // 자동 순환 마지막 변경 시각

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
  Serial.println("RGB LED : " + color[Num]);
}

// 색 상태를 dir(+1/-1)만큼 이동 → LED 표시 → 색 이름 발행
void stepColor(int dir) {
  colorIndex = (colorIndex + dir + 5) % 5; // 0에서 -1 이면 4(백색)
  RGBLED_Display(colorIndex);
  publishMessage(outTopicLedColor, color[colorIndex]);
}

void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정
  Serial.begin(115200); // 통신속도 설정
  RGBLED_Display(0);    // 시작은 끄기
  setup_wifi(); // wifi 접속
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 구독 메시지 수신 시 호출될 함수 지정
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 수신 메시지 처리 및 연결 유지

  // AUTO_MODE 해석: 방향이 정해지면 AUTO_INTERVAL마다 한 칸씩 자동 이동
  if (AUTO_MODE && autoDir != 0 && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    stepColor(autoDir);
  }
}

// WiFi 접속 (교수님 원본)
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA); // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password); // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) { // 접속될 때까지 대기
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
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 랜덤 숫자 추가
    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic); // 구독할 토픽 지정
      publishMessage(outTopicLedColor, color[colorIndex]); // 접속 시 현재 색 알림
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// 구독 메시지 수신 시 호출: "Up" → 한 칸 앞, "Down" → 한 칸 뒤
void callback(char* topic, byte* payload, unsigned int length) {
  String stringPayload = "";
  for (unsigned int i = 0; i < length; i++) { // 페이로드를 문자열로
    stringPayload += (char)payload[i];
  }
  stringPayload.trim();
  Serial.println("Message arrived [" + String(topic) + "] " + stringPayload);

  if ((String)topic == inTopic) {
    int dir = 0;
    if (stringPayload.equalsIgnoreCase(CMD_UP)) dir = 1;
    else if (stringPayload.equalsIgnoreCase(CMD_DOWN)) dir = -1;
    else { Serial.println("알 수 없는 명령 (Up/Down 만 가능)"); return; }

    if (AUTO_MODE) { autoDir = dir; lastTime = millis(); }
    stepColor(dir); // 받자마자 한 칸 이동
  }
}
// ===== [명령 처리 끝] =====

// 토픽 발행 (교수님 원본 publishMessage)
void publishMessage(const char* topic, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  client.publish(topic, publishPayload); // 토픽 발행
}
