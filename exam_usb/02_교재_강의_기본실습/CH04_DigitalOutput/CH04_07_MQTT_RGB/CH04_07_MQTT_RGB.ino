/*
 * ==================================================================
 * 코드명   : CH04_07_MQTT_RGB
 * 분류     : [수업] 교재 실험 4-7 / 강의 4주 MQTT 3색 LED 제어 기반 (강의판 오류 → 교재판 채택)
 * 구현 기능: 토픽 4개 구독 — nodeMCU/LED(온보드+외부 LED), nodeMCU/Red·Green·Blue(RGB 각 색 ON/OFF)
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 교재 p.131~139 (실험 4-7), 강의 [4주] 디지털출력 p.35~44
 *            original_code/CH04/CH04-07_MQTT_RGB_book.txt, CH04-07_MQTT_RGB_lec.txt
 * 준비 부품: NodeMCU 1, LED 1 + 220Ω 1, 캐소드 공통형 RGB LED 1 + 220Ω 3, MQTT Dashboard 앱(Slide 위젯 3개)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : 온보드 LED D4(GPIO2) / 외부 LED D5(GPIO14)-220Ω-LED-GND
 *            RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps
 * 입력 예시: (앱) nodeMCU/Red 에 1  /  nodeMCU/Blue 에 0  /  nodeMCU/LED 에 1
 * 예상 출력: Message arrived [nodeMCU/Red] 1   (빨강 켜짐)
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → MQTT 없는 대체: CH04_05_SerialRGBCtrl, _EXTRA_자체제작/CH04_X04_SerialRGBCommand
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 핀
 * 원본 대비: 교재판 기준. 강의판은 const int ledPin 선언과 pinMode(ledPin, OUTPUT)이 없는데 callback에서
 *            ledPin을 사용 → 그대로는 컴파일 오류("'ledPin' was not declared") → 선언 있는 교재판 채택.
 *            SSID/비밀번호 자리표시자로 교체. colorBlueTopic 주석 "Red Led"(원문 복사 실수) → "Blue Led"로 정정.
 *            "WiFiconnected to "(교재 띄어쓰기 누락) → "WiFi connected to ". 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid= "your_ssid"; //WiFi 네트워크 이름 넣기
const char* password = "your_password"; // WiFi 네트워크 비번 넣기

const char* mqtt_server= "test.mosquitto.org"; //mqtt 브로커

// 토픽설정-------------------------
const char* inTopic= "nodeMCU/LED"; // 클라이언트 구독 토픽
const char* colorRedTopic= "nodeMCU/Red"; // Red Led 구독 토픽
const char* colorGreenTopic= "nodeMCU/Green"; // Green Led 구독 토픽
const char* colorBlueTopic= "nodeMCU/Blue"; // Blue Led 구독 토픽 (원문 주석 "Red Led"는 오타)

const int ledPin=14; //D5 LED에 연결된 핀 번호 정의
const int rLedPin= 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin= 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin= 0; // D3 3색 LED 중 파란색LED와 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient); // 생성된 TCP 클라이언트를 이용하여
                                // MQTT 클라이언트 인스턴스 생성

// 핀 설정, WiFi 접속, MQTT 서버·콜백 등록
void setup() {
  pinMode(BUILTIN_LED, OUTPUT); // 온보드 LED  핀 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, HIGH); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, LOW); // 초기상태로 오프보드 LED 끔

  pinMode(rLedPin, OUTPUT); // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력 설정
  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED끄기)

  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); //wifi 네트워크 접속
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  client.setCallback(callback); //구독 토픽에 대한 메시지를 받았을 때 호출될 함수 지정
}

// MQTT 연결 유지 + 수신 메시지 처리
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지
}

// WiFi STA 모드로 AP에 접속
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.mode(WIFI_STA); // WiFi를 STA 모드로 설정
  WiFi.begin(ssid, password); // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) { // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); //AP에 의해 ESP 모듈에 할당된 IP 출력
}

// MQTT 브로커에 접속될 때까지 재시도, 접속되면 토픽 4개 구독
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId= "ESP8266Client-"; // 클라이언트 Id
    clientId+= String(random(0xffff), HEX); // 클라이언트 Id에 램덤숫자 추가

    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);

      client.subscribe(inTopic); // 구독할 토픽 지정
      client.subscribe(colorRedTopic); // 구독할 토픽 지정
      client.subscribe(colorGreenTopic); // 구독할 토픽 지정
      client.subscribe(colorBlueTopic); // 구독할 토픽 지정
    }
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// 토픽별로 분기: LED / Red / Green / Blue, 페이로드 첫 글자 '1'=ON, 그 외=OFF
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i= 0; i< length; i++) { // 구독메시지 페이로드 출력
    Serial.print((char)payload[i]);
  }
  Serial.println();

  // ===== [시험 수정 구간: 명령 처리] =====
  if((String)topic == inTopic) { // 구독 토픽 확인
    if ((char)payload[0] == '1') { // 페이로드 1이면
      Serial.println("온보드 LED ON, 오프보드 LED ON");
      digitalWrite(BUILTIN_LED, LOW);   // 온보드 LED 켬
      digitalWrite(ledPin, HIGH);  // 오프보드 LED 켬

    } else { // 페이로드 0이면
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
      digitalWrite(BUILTIN_LED, HIGH);  // 온보드 LED 끔
      digitalWrite(ledPin, LOW);  // 오프보드 LED 끔
    }
  }
  else if((String)topic == colorRedTopic) {
    if ((char)payload[0] == '1') { // 페이로드 1이면
      digitalWrite(rLedPin, HIGH);   // Red LED 켬
    } else { // 페이로드 0이면
      digitalWrite(rLedPin, LOW);  // Red LED 끔
    }
  }
  else if((String)topic == colorGreenTopic) {
    if ((char)payload[0] == '1') { // 페이로드 1이면
      digitalWrite(gLedPin, HIGH);   // Green LED 켬
    } else { // 페이로드 0이면
      digitalWrite(gLedPin, LOW);  // Green LED 끔
    }
  }
  else if((String)topic == colorBlueTopic) {
    if ((char)payload[0] == '1') { // 페이로드 1이면
      digitalWrite(bLedPin, HIGH);   // Blue LED 켬
    } else { // 페이로드 0이면
      digitalWrite(bLedPin, LOW);  // Blue LED 끔
    }
  }
  // ===== [수정 구간 끝] =====
}
