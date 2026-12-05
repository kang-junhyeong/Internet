/*
 * ==================================================================
 * 코드명   : CH06_06_MQTT_TMP36
 * 분류     : [수업] 강의 6주 p.20~22 / 교재 실험 6-6 기반 (SSID 자리표시자만 변경)
 * 구현 기능: 2초마다 TMP36 온도를 읽어 시리얼 출력 + MQTT 토픽 nodeMCU/tmp36/Temp 로 발행
 * 장/주차  : 6장 아날로그 입력 (MQTT) / 6주
 * 출처     : 강의 [6주] p.17~26, 교재 p.184~189 (실험 6-6)
 *            original_code/CH06/CH06-06_MQTT_TMP36_lec.txt, CH06-06_MQTT_TMP36_book.txt
 * 준비 부품: NodeMCU 1, TMP36 1, 스마트폰 MQTT Dashboard 앱 (Gauge: Subscribe nodeMCU/tmp36/Temp, 0~50)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : TMP36 1-3V, 2-A0(ADC0), 3-GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: WiFi connected to your_ssid / connected totest.mosquitto.org
 *             Temperature : 26.00 C
 *            Publish message: 26.00
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883)
 *            → 오프라인 대체: CH06_01_TMP36 / _EXTRA_자체제작/CH06_X04_SerialSensorQuery
 * 수정할 곳: [시험 수정 구간] 검색 → ssid, password, 브로커, 토픽, 주기
 * 원본 대비: 강의본 기준. ssid/password "**********" → "your_ssid"/"your_password" 자리표시자.
 *            주기 2000 을 상수 INTERVAL 로 분리(값 동일). 그 외 로직 변경 없음
 *            (교재본 "WiFiconnected to " 오식은 강의본 "WiFi connected to " 사용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입

// ===== [시험 수정 구간] =====
const int tmp36TempPin = 0; // 온도센서와 연결된 핀번호 변수 정의 (A0)

const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커

// 토픽설정------------------------
const char* outTopicTemp = "nodeMCU/tmp36/Temp"; // 클라이언트 발행 토픽

const unsigned long INTERVAL = 2000; // 발행 주기(ms)
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수 (char)

// 시리얼·WiFi·MQTT 서버 설정
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// MQTT 연결 유지 + 2초마다 온도 발행
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (millis() - lastTime > INTERVAL) { // 2초가 지났는지 확인
    lastTime = millis(); // 현재시간을 이전시간에 저장

    int getTempC = analogRead(tmp36TempPin); //아날로그 입력핀에서 AD값 읽음
    float voltage = getTempC*3.3/1023.0; // V 단위로 전압값 환산
    float tempC = voltage *100 - 50; // 온도로 환산

    Serial.println(" Temperature : "+String(tempC)+" C"); //온도 출력

    String tempCString=String(tempC);
    publishMessage("tmp36Temp",tempCString); // 토픽 발행
  }
}

// 문자열을 char 배열로 바꿔 종류에 맞는 토픽으로 발행
void publishMessage(String topicKind, String message) {

  message.toCharArray(publishPayload,message.length()+1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);

  if (topicKind == "tmp36Temp" ) {
    client.publish(outTopicTemp, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
  }
}

// WiFi STA 모드 접속
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.mode(WIFI_STA); // WiFi를 STA모드로 설정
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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

// MQTT 브로커 재접속 (랜덤 클라이언트 ID)
void reconnect() {

  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 랜덤 숫자 추가

    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면

      Serial.print("connected to");
      Serial.println(mqtt_server);

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}
