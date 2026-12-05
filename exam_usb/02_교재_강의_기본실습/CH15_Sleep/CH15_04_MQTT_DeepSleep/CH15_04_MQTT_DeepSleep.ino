/*
 * ==================================================================
 * 코드명   : CH15_04_MQTT_DeepSleep
 * 분류     : [수업] 강의 MQTT+깊은수면 / 교재 실험 15-3 기반 (ssid 자리표시자만 변경)
 * 구현 기능: 깨어날 때마다 WiFi·MQTT 연결 → DHT22 온습도를 토픽 nodeMCU/DHT/Temp, nodeMCU/DHT/Humi 로 발행
 *            → delay(300) → 30초 깊은 수면 (타이머 깨우기, D0↔RST)
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 강의 p.40~47 / 교재 p.461~466, original_code/CH15/CH15-04_MQTT_DeepSleep_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, DHT22 1, 점퍼선(D0-RST), 스마트폰 MQTT Dashboard 앱(Gauge 2개)
 * 라이브러리: ESP8266WiFi(코어), PubSubClient, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1-3V3, 2(DATA)-D7(GPIO13), 4-GND (교재. 강의는 D6=12) / 업로드 "후에" D0(GPIO16)↔RST
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: Temperature: 24.30 *C / Humidity: 35.20 % / Publish message: 24.30 / Publish message: 35.20 /
 *            30초 동안 수면모드로 들어 갑니다.
 * 인터넷   : 필요 — WiFi + MQTT 브로커(test.mosquitto.org:1883). 시험장 실행 불가(참고용)
 *            오프라인 대체: CH15_02_DeepSleep_TimerWake (같은 측정→깊은 수면 30초 흐름, 시리얼 출력)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, DHTPin, sTime
 * 원본 대비: 교재판 로직 그대로. ssid/password → "your_ssid"/"your_password" 자리표시자,
 *            "WiFiconnected to "(교재 공백 누락) → "WiFi connected to ".
 *            참고: publish 뒤 delay(300)은 원문 강조("지연 필요 !!!!") — 지우지 말 것.
 * 검수 수정: (독립 검수 2026-12-05) 인터넷 없는 대체 스케치 경로 표기 추가 — 코드 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입
#include "DHT.h"  // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid= "your_ssid"; //WiFi 네트워크 이름
const char* password =  "your_password"; // WiFi 네트워크 비번

const char* mqtt_server= "test.mosquitto.org"; //mqtt 브로커
// 토픽설정------------------------
const char* outTopicTemp= "nodeMCU/DHT/Temp"; // 클라이언트 발행 토픽
const char* outTopicHumi= "nodeMCU/DHT/Humi"; // 클라이언트 발행 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient); // 생성된 TCP 클라이언트를 이용하여
                                // MQTT 클라이언트 인스턴스 생성

// ===== [시험 수정 구간] =====
const int DHTPin=13; // D7 DHT 센서에 연결된 핀 번호 변수 정의 (강의판 12 = D6)
const unsigned long sTime= 30000000; // 30초 (단위 µs)
// ===== [수정 구간 끝] =====
#define DHTType DHT22   // DHT 타입 결정 DHT 22
DHT dht(DHTPin, DHTType); // DHT 인스턴스 생성

char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수

// 초기화: DHT, WiFi, MQTT 서버 등록 (깨어날 때마다 다시 실행)
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200);  // 통신속도 설정
  dht.begin();  //DHT 센서 초기화

  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// 반복(사실상 1회): MQTT 연결 → 측정·발행 → 깊은 수면
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  float h = dht.readHumidity(); // 습도 읽기
  float t = dht.readTemperature(); // 온도 읽기
  // 온도 값이나 습도 값을 읽을 수 있는지 체크
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT 센서 값을 읽는데 실패 !");
    return;
  }
  Serial.println();
  Serial.println("Temperature: "+(String)t+" *C ");
  Serial.println("Humidity: "+(String)h+" %");

  String tString=String(t);
  publishMessage("Temp",tString); // 온도 토픽에 대한 메시지 발행
  String hString=String(h);
  publishMessage("Humi",hString); // 습도 토픽에 대한 메시지 발행

  Serial.println();
  Serial.println("30초 동안 수면모드로 들어 갑니다.");
  delay(300); // 지연 필요 !!!!
  ESP.deepSleep(sTime); // 30초 동안 절전모드 진입
}

// WiFi 공유기(AP)에 연결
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
  Serial.println(WiFi.localIP()); // AP에 의해 ESP 모듈에 할당된 IP 출력
}

// 토픽 종류(Temp/Humi)에 맞게 메시지 발행
void publishMessage(String HumiTemp, String message) {
   message.toCharArray(publishPayload,message.length()+1); // String을 문자배열로 변환
   Serial.print("Publish message: ");
   Serial.println(publishPayload);

   if (HumiTemp== "Humi" ) {
      client.publish(outTopicHumi, publishPayload); // 토픽에 대한 메시지 발행
   }
   else if (HumiTemp== "Temp" ) {
      client.publish(outTopicTemp, publishPayload); // 토픽에 대한 메시지 발행
   }
}

// MQTT 브로커에 연결될 때까지 재시도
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
    }
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}
