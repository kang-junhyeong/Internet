/*
 * ==================================================================
 * 코드명   : CH07_X06_ColorPicker_MQTT
 * 분류     : [자체] 과제 8주(2) "MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어" 풀이 (MQTT 버전)
 * 구현 기능: MQTT 앱 Color Picker 가 토픽 nodeMCU/rgba 로 보내는 "rgba(rrr, ggg, bbb, 1)" 을 구독·파싱해
 *            RGB LED PWM 출력. 처리 결과를 nodeMCU/rgba/state 로 "R,G,B" 발행(앱 확인용)
 *            파서는 CH07_X05_ColorPicker_Serial 과 동일 (공백 유무, rgb(), 괄호 없음, #RRGGBB 허용)
 * 장/주차  : 7장 아날로그 출력(PWM) + 3장 MQTT / 과제 8주(2) (task/8.png)
 * 출처     : 자체 제작 (MQTT 골격은 CH07_05_MQTT_PWM_LED 의 setup_wifi()/reconnect()/callback() 구조,
 *            핀·analogWriteRange(255) 는 CH07_06_RGB_RandomColor 기준. 파싱 코드는 수업 자료에 없음)
 * 준비 부품: NodeMCU 1, 캐소드 공통형 RGB LED 1, 220옴 저항 3, 스마트폰 MQTT 앱(IoT MQTT Panel 등)
 *            앱 설정: 브로커 test.mosquitto.org:1883, Color Picker 판넬, Topic nodeMCU/rgba, 포맷 RGB(rgba(...))
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : R-220옴-D1(GPIO5), G-220옴-D2(GPIO4), B-220옴-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (앱 Color Picker) rgba(255, 0, 0, 1)
 * 예상 출력: Message arrived [nodeMCU/rgba] rgba(255, 0, 0, 1)
 *            RGB : 255 0 0
 *            Publish message: 255,0,0
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → 오프라인 대체: CH07_X05_ColorPicker_Serial (같은 파서, 시리얼 입력)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽, 핀, COMMON_ANODE
 * 원본 대비: 해당 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int rLedPin = D1;            // 빨강 (GPIO5)
const int gLedPin = D2;            // 초록 (GPIO4)
const int bLedPin = D3;            // 파랑 (GPIO0)
const bool COMMON_ANODE = false;   // 애노드 공통형이면 true (값 반전)

const char* ssid = "your_ssid";         // WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커

const char* inTopic = "nodeMCU/rgba";          // 구독 토픽 (앱 Color Picker 가 발행)
const char* outTopic = "nodeMCU/rgba/state";   // 발행 토픽 (처리 결과 "R,G,B")
// ===== [수정 구간 끝] =====

WiFiClient espClient;            // 네트워크 클라이언트
PubSubClient client(espClient);  // MQTT 클라이언트 인스턴스 생성

int rValue = 0, gValue = 0, bValue = 0; // 파싱 결과 (0~255)
float aValue = 1.0;                     // 파싱 결과 알파 (사용 안 함)
char publishPayload[50];                // 발행 메시지 페이로드

// 핀·PWM·WiFi·MQTT 초기화
void setup() {
  Serial.begin(115200); // 통신속도 설정
  analogWriteRange(255); // 8비트 0~255 (Color Picker 값 범위와 같게)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Write(0, 0, 0);

  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); // 구독 토픽 메시지 수신 시 호출될 함수 지정
}

// MQTT 연결 유지
void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); // 수신 메시지 처리 및 연결 유지
}

// WiFi STA 모드 접속
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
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

// 구독 메시지 수신: rgba 문자열 파싱 → RGB LED 출력 → 결과 발행
void callback(char* topic, byte* payload, unsigned int length) {
  String stringPayload = "";
  for (unsigned int i = 0; i < length; i++) { // 페이로드를 String 으로 변환
    stringPayload += (char)payload[i];
  }
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(stringPayload);

  if ((String)topic == inTopic) { // 구독 토픽 확인
    if (parseRGBA(stringPayload)) {
      RGBLED_Write(rValue, gValue, bValue);
      publishMessage(String(rValue) + "," + String(gValue) + "," + String(bValue));
    } else {
      Serial.println("형식 오류 → 예: rgba(255, 0, 0, 1)");
    }
  }
}

// 처리 결과 발행
void publishMessage(String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  client.publish(outTopic, publishPayload);
}

// MQTT 브로커 재접속 후 토픽 구독
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    String clientId = "ESP8266Client-"; // 랜덤 클라이언트 ID 생성
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic); // 구독할 토픽 지정
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// "rgba(r, g, b, a)" / "rgb(r,g,b)" / "r,g,b" / "#RRGGBB" 파싱 → rValue,gValue,bValue,aValue (성공 true)
bool parseRGBA(String s) {
  s.trim();
  aValue = 1.0;

  // 1) #RRGGBB (16진수) 형식
  if (s.startsWith("#") && s.length() == 7) {
    for (int i = 1; i < 7; i++) {
      if (!isHexadecimalDigit(s.charAt(i))) return false;
    }
    rValue = (int)strtol(s.substring(1, 3).c_str(), NULL, 16);
    gValue = (int)strtol(s.substring(3, 5).c_str(), NULL, 16);
    bValue = (int)strtol(s.substring(5, 7).c_str(), NULL, 16);
    return true;
  }

  // 2) 괄호 안쪽만 꺼내기: "rgba(" 이후 ~ ")" 이전
  int open = s.indexOf('(');
  int close = s.lastIndexOf(')');
  String inner = s;
  if (open >= 0) {
    if (close < 0 || close < open) close = s.length(); // 닫는 괄호 빠져도 허용
    inner = s.substring(open + 1, close);
  }

  // 3) 쉼표로 나누기 (최소 3개 값)
  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1); // 4번째(알파) 구분 쉼표, 없으면 -1

  String rs = inner.substring(0, c1);
  String gs = inner.substring(c1 + 1, c2);
  String bs = (c3 < 0) ? inner.substring(c2 + 1) : inner.substring(c2 + 1, c3);
  rs.trim(); gs.trim(); bs.trim(); // "ggg", "bbb" 앞 공백 제거

  if (!isNumber(rs) || !isNumber(gs) || !isNumber(bs)) return false;

  rValue = constrain(rs.toInt(), 0, 255);
  gValue = constrain(gs.toInt(), 0, 255);
  bValue = constrain(bs.toInt(), 0, 255);

  if (c3 >= 0) { // 알파 값 (예: 1, 0.5)
    String as = inner.substring(c3 + 1);
    as.trim();
    if (as.length() > 0) aValue = constrain(as.toFloat(), 0.0, 1.0);
  }
  return true;
}

// 문자열이 0~9 숫자로만 이루어졌는지 확인
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// 값 제한(0~255) 후 RGB LED 에 PWM 출력
void RGBLED_Write(int r, int g, int b) {
  r = constrain(r, 0, 255);
  g = constrain(g, 0, 255);
  b = constrain(b, 0, 255);
  Serial.println("RGB : " + String(r) + " " + String(g) + " " + String(b));
  if (COMMON_ANODE) { // 애노드 공통형은 값 반전
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}
