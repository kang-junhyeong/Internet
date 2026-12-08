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
// [공통] 없음 — 아래 코드만 사용 (RGB_Common.h 인라인화 완료)
// [구성] INCLUDE: <ESP8266WiFi.h>, <PubSubClient.h>
// GLOBAL: rLedPin, gLedPin, bLedPin, ssid, password, mqttServer, mqttPort, subTopic, espClient, client
// FUNCTION: RGBLED_Display, callback
// SETUP: Serial.begin(115200); pinMode 3개; WiFi.begin; client.setServer; client.setCallback
// LOOP: 연결 → 구독 → client.loop()
// [수정] 토픽/색 매핑 변경, 핀 변경은 상단 #define 수정
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define rLedPin / gLedPin / bLedPin
// 색 매핑 변경       → RGBLED_Display 내 switch-case
// WiFi 정보 변경     → ssid / password 변수
// 토픽 변경          → subTopic 변수
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// ★ 인터넷 의존 — 시험장에서 WiFi 없으면 사용 불가
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// ===== [2. GLOBAL] =====
// [수정] 색상 핀 변경 시 여기만 수정
#define rLedPin 13 // [수정] R → D7(GPIO13)
#define gLedPin 15 // [수정] G → D8(GPIO15)
#define bLedPin 16 // [수정] B → D0(GPIO16)
// [주의] bLedPin=16(D0)은 analogWrite 불가 → digitalWrite만 사용

// ===== [시험 수정 구간] =====
const char* ssid       = "YOUR_SSID";   // [수정] WiFi SSID
const char* password   = "YOUR_PASS";   // [수정] WiFi 비밀번호
const char* mqttServer = "broker.hivemq.com"; // [수정] 브로커 주소
const int   mqttPort   = 1883;
const char* subTopic   = "iot/rgb";     // [수정] 구독 토픽
// ===== [수정 구간 끝] =====

WiFiClient   espClient;
PubSubClient client(espClient);


// ===== [3. FUNCTION] =====
// [역할] 번호(0~4)에 따라 RGB LED 색 출력
// [입력] Num: 0=끄기 1=빨강 2=초록 3=파랑 4=백색
// [주의] 공통음극(COMMON_CATHODE): HIGH=켜짐, LOW=꺼짐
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

// [역할] MQTT 메시지 수신 콜백 → RGB 제어
// [예시] 토픽 "iot/rgb" 에 "1" 발행 → 빨강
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
  // [공통] 출력 핀 초기화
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
