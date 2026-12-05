/*
 * ==================================================================
 * 코드명   : T10_A_MQTT_Original
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 10주 "터치 스위치 HW 인터럽트, 타이머 인터럽트 처리 및 3색 LED 제어와
 *            MQTT 통신을 통한 모니터링 (1)" (원문 그대로 MQTT판)
 * 구현 기능: 터치스위치 하강 에지(터치)·상승 에지(뗌) 모두 하드웨어 인터럽트(CHANGE).
 *            터치하면 0.2초 타이머 인터럽트(Ticker) 시작 → 5회(1초)마다 RED → GREEN → BLUE → 꺼짐 → RED … 순차 표시.
 *            터치 순간 바로 RED 켜짐(1초 뒤부터 다음 색). 손을 떼면 ISR에서 즉시 LED 끔 + 타이머 정지.
 *            색이 바뀔 때마다 nodeMCU/ledColor 로 발행 → 앱 Text Log 에 색 표시.
 *            (원문 "LED 소리 순차 제어"는 "색"의 오타로 해석)
 * 장/주차  : 8장 HW 인터럽트 + 9장 타이머 인터럽트 + 3장 MQTT / 과제 10주
 * 출처     : survey/TASKS.md 10.png, original_code/CH09/CH09-07_MQTTPIRTicker_lec.txt(ISR 플래그→loop 발행),
 *            CH09/CH09-05_RGBTicker100ms_book.txt(intCount 누적→색 변경), CH08/CH08-06_TouchRGB_book.txt
 * 준비 부품: NodeMCU 1, 터치스위치 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 스마트폰 MQTT 앱
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, Ticker(코어 내장)
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND (터치 시 LOW 출력 모듈 기준)
 *            RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps (출력 확인용)
 * 입력 예시: 터치 유지 3.5초 후 뗌
 * 예상 출력: 터치 시작 → RED → (1초) GREEN → (1초) BLUE → (1초) 꺼짐 → 터치 해제 → 꺼짐(터치 해제)
 *            각 줄마다 Publish message: RED / GREEN / BLUE / 꺼짐 / 꺼짐(터치 해제)
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org 브로커)
 *            → 오프라인 대체(검수 수정: 참조 추가): T10_B_Serial (시리얼) / T10_C_LoRa_A_Gateway + T10_C_LoRa_B_EndNode (LoRa 2대)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 토픽, 핀, TOUCH_ACTIVE_LOW, TIMER_MS, TICKS_PER_STEP,
 *            colorOrder(순서), START_IMMEDIATE
 * 원본 대비: 교수님 ISR→플래그→loop 발행 구조 사용, 과제 로직 자체 작성 (ISR에 IRAM_ATTR, 공유 변수 volatile)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <Ticker.h>       // Ticker 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";          // WiFi 네트워크 이름
const char* password = "your_password";  // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커
const char* outTopicLedColor = "nodeMCU/ledColor"; // 발행: 색 (Text Log)

const int touchSensorPin = 2; // D4 터치스위치
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean TOUCH_ACTIVE_LOW = true;   // true: 터치=LOW(원문 "터치할 때 하강 에지"), false: 터치=HIGH
const int TIMER_MS = 200;                // 타이머 인터럽트 주기 0.2초
const int TICKS_PER_STEP = 5;            // 5회 × 0.2초 = 1초마다 색 변경
const boolean START_IMMEDIATE = true;    // true: 터치 즉시 첫 색(RED), false: 1초 뒤 첫 색
#define ORDER_LEN 4
int colorOrder[ORDER_LEN] = {1, 2, 3, 0}; // RED → GREEN → BLUE → 꺼짐 (번호는 RGBLED_Display 기준)
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
char publishPayload[50];
Ticker timer2; // Ticker 객체 생성

String color[] = {"꺼짐", "RED", "GREEN", "BLUE", "WHITE"}; // RGBLED_Display 번호별 이름

volatile boolean touchActive = false;  // 터치 중인지
volatile boolean touchStart = false;   // ISR → loop: 터치 시작 (타이머 시작 요청)
volatile boolean touchEnd = false;     // ISR → loop: 터치 해제
volatile boolean colorChanged = false; // 타이머 ISR → loop: 색 변경
volatile int intCount = 0;             // 타이머 인터럽트 횟수
volatile int stepIdx = 0;              // colorOrder 안의 현재 위치

// 하드웨어 인터럽트 ISR (CHANGE): 터치/뗌 판별. Serial·delay 금지
void IRAM_ATTR touchChange() {
  boolean level = digitalRead(touchSensorPin);
  boolean touched = TOUCH_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
  if (touched && !touchActive) {          // 하강 에지(터치)
    touchActive = true;
    intCount = 0;
    stepIdx = START_IMMEDIATE ? 0 : ORDER_LEN - 1; // 즉시 모드면 첫 색부터
    if (START_IMMEDIATE) colorChanged = true;
    touchStart = true;
  } else if (!touched && touchActive) {   // 상승 에지(뗌) → 즉시 LED 끔
    touchActive = false;
    digitalWrite(rLedPin, LOW);
    digitalWrite(gLedPin, LOW);
    digitalWrite(bLedPin, LOW);
    touchEnd = true;
  }
}

// 타이머 인터럽트 ISR (0.2초마다): 5회째마다 다음 색
void IRAM_ATTR timerISR() {
  if (!touchActive) return;
  intCount++;
  if (intCount >= TICKS_PER_STEP) {
    intCount = 0;
    stepIdx = (stepIdx + 1) % ORDER_LEN;
    colorChanged = true;
  }
}

// RGB LED 색 표시 (0:꺼짐, 1:RED, 2:GREEN, 3:BLUE, 4:WHITE)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  pinMode(touchSensorPin, INPUT);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  // 하강·상승 에지 모두 → CHANGE
  attachInterrupt(digitalPinToInterrupt(touchSensorPin), touchChange, CHANGE);
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop();

  if (touchStart) {                           // 터치 시작 → 0.2초 타이머 시작
    touchStart = false;
    timer2.attach_ms(TIMER_MS, timerISR);
    Serial.println("터치 시작 → 타이머(" + String(TIMER_MS) + "ms) 시작");
  }

  if (colorChanged) {                         // 색 변경 → 표시 + 발행
    colorChanged = false;
    if (touchActive) {                        // 뗀 직후 늦게 온 변경은 무시 (꺼짐 유지)
      int c = colorOrder[stepIdx];
      RGBLED_Display(c);
      Serial.println("LED : " + color[c]);
      publishMessage(outTopicLedColor, color[c]);
    }
  }

  if (touchEnd) {                             // 터치 해제 → 타이머 정지, 꺼짐 발행
    touchEnd = false;
    timer2.detach();
    RGBLED_Display(0);
    Serial.println("터치 해제 → LED 꺼짐");
    publishMessage(outTopicLedColor, "꺼짐(터치 해제)");
  }
}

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

// MQTT 브로커 재접속 (교수님 원본, 발행만)
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// 토픽 발행 (교수님 원본 publishMessage)
void publishMessage(const char* topic, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  client.publish(topic, publishPayload);
}
