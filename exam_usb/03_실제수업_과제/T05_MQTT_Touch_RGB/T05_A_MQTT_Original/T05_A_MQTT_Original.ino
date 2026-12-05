/*
 * ==================================================================
 * 코드명   : T05_A_MQTT_Original
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 5주(2) "MQTT 통신을 활용한 터치 센서 제어" (원문 그대로 MQTT판)
 * 구현 기능: 시리얼 모니터에 1 입력 → 정방향 모드: 터치 상승 에지마다 끄기(0)→빨간색(1)→초록색(2)→노란색(3)
 *            →파란색(4)→백색(5)→끄기(0)… / 2 입력 → 역방향 모드(백색←…). 바뀐 색을 시리얼에 출력.
 *            MQTT로 터치 횟수(nodeMCU/touchNum → Progress 판넬), 색(nodeMCU/ledColor → Text Log 판넬) 발행.
 *            아무것도 입력하지 않았을 때는 정방향(1)이 기본 (교재 실험 5-3 choice='1' 방식).
 * 장/주차  : 5장 디지털 입력 + 3장 MQTT / 과제 5주(2)
 * 출처     : survey/TASKS.md 5.png, original_code/CH05/CH05-07_Touch_MQTT_lec.txt(토픽·publishMessage),
 *            CH05/CH05-03_Touch_RGB_SerialEdge_book.txt(시리얼 선택+에지 검출)
 * 준비 부품: NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + 220Ω 3, 스마트폰 MQTT 앱
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1 (정방향) / 2 (역방향) + 터치
 * 예상 출력: > 1 → 정방향 모드 / (터치) 터치 횟수: 1, 색: 빨간색 → Publish message: 1 / Publish message: 빨간색
 *            > 2 → 역방향 모드 / (터치) 터치 횟수: 2, 색: 끄기 / (터치) 터치 횟수: 3, 색: 백색
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org 브로커)
 *            → 오프라인 대체(검수 수정: 참조 추가): T05_B_Serial (시리얼) / T05_C_LoRa_A_Gateway + T05_C_LoRa_B_EndNode (LoRa 2대)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 토픽, 핀, RISING_EDGE(에지 방향), 기본 모드
 * 원본 대비: 교수님 MQTT·에지 검출 구조 사용, 6색·방향 선택·누적 횟수는 자체 작성
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : 교재 터치모듈(IM120710023)은 "터치=LOW". 이 경우 상승 에지 = 손을 뗄 때 색이 바뀜.
 *            터치 순간에 바뀌게 하려면 RISING_EDGE=false.
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";          // WiFi 네트워크 이름
const char* password = "your_password";  // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커

const char* outTopicTouchNum = "nodeMCU/touchNum"; // 발행: 터치 횟수 (Progress)
const char* outTopicLedColor = "nodeMCU/ledColor"; // 발행: 색 (Text Log)

const int touchSensorPin = 2; // D4 터치센서
const int rLedPin = 5; // D1 빨간색
const int gLedPin = 4; // D2 초록색
const int bLedPin = 0; // D3 파란색

const boolean RISING_EDGE = true; // true: 상승 에지(LOW→HIGH, 원문), false: 하강 에지(HIGH→LOW)
char choice = '1';                // 기본 모드 '1' 정방향 / '2' 역방향
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성
char publishPayload[50]; // 발행 메시지 페이로드

boolean lastTouch = LOW;    // 이전 터치스위치 상태
boolean currentTouch = LOW; // 현재 터치스위치 상태
int touchInputNum = 0;      // 터치 횟수 (누적, 방향과 무관하게 증가)
int colorNum = 0;           // 현재 색 번호 0~5
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"}; // 0~5

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break; // 노랑=R+G
    case 4 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break; // 백색
  }
}

void setup() {
  Serial.begin(115200); // 통신속도 설정
  pinMode(touchSensorPin, INPUT); // 터치센서 입력
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  lastTouch = digitalRead(touchSensorPin); // 시작 상태 기억 (부팅 직후 오검출 방지)

  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  Serial.println("=============================================");
  Serial.println("1. 정방향 (끄기→빨강→초록→노랑→파랑→백색), 디폴트");
  Serial.println("2. 역방향 (백색→파랑→노랑→초록→빨강→끄기)");
  Serial.println("==> 시리얼 모니터에 1 또는 2 입력 (줄 끝 '새 줄')");
  Serial.println("=============================================");
}

void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 수신 메시지 처리 및 연결 유지

  // 시리얼 모드 선택
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim(); // '\r' 제거
    if (in == "1" || in == "2") {
      choice = in.charAt(0);
      Serial.println(choice == '1' ? "정방향 모드" : "역방향 모드");
    } else if (in.length() > 0) {
      Serial.println("1 또는 2 만 입력");
    }
  }

  // 터치 에지 검출
  currentTouch = digitalRead(touchSensorPin); // 현재 터치스위치 상태 읽음
  boolean edge = RISING_EDGE ? (lastTouch == LOW && currentTouch == HIGH)
                             : (lastTouch == HIGH && currentTouch == LOW);
  if (edge) {
    touchInputNum++; // 터치 횟수 누적
    if (choice == '1') colorNum = (colorNum + 1) % 6; // 정방향
    else               colorNum = (colorNum + 5) % 6; // 역방향 (0에서 → 5 백색)
    RGBLED_Display(colorNum);
    Serial.println("터치 횟수: " + String(touchInputNum) + ", 색: " + color[colorNum]);
    publishMessage(outTopicTouchNum, String(touchInputNum)); // Progress 판넬
    publishMessage(outTopicLedColor, color[colorNum]);       // Text Log 판넬
  }
  lastTouch = currentTouch; // 이전 상태 갱신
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

// MQTT 브로커 재접속 (교수님 원본, 발행만 하므로 구독 없음)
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
