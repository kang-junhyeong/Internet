/*
 * ==================================================================
 * 코드명   : CH15_06_MQTT_ModemSleep
 * 분류     : [수업] 강의 MQTT+모뎀수면 / 교재 실험 15-5 기반 (ssid 자리표시자·주석 오류만 수정)
 * 구현 기능: 평소 모뎀 수면(WiFi OFF). 10초마다 깨어나 WiFi·MQTT 연결 → DHT22 온습도를
 *            nodeMCU/DHT/Temp, nodeMCU/DHT/Humi 로 발행 → delay(300) → 다시 모뎀 수면 (리셋 없음, 변수 유지)
 * 장/주차  : 15장 수면모드 / 14주
 * 출처     : 강의 p.21~31 / 교재 p.471~476, original_code/CH15/CH15-06_MQTT_ModemSleep_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, DHT22 1, 스마트폰 MQTT Dashboard 앱(Gauge 2개: 온도 0~50, 습도 0~100)
 * 라이브러리: ESP8266WiFi(코어), PubSubClient, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1-3V3, 2(DATA)-D7(GPIO13), 4-GND (교재 그림 15.11. 강의는 D6=12). 별도 배선 없음
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음
 * 예상 출력: Connecting to ... / Temperature: 24.30 *C / Humidity: 35.20 % / Publish message: ... /
 *            Modem sleep으로 들어감
 * 인터넷   : 필요 — WiFi + MQTT 브로커(test.mosquitto.org:1883). 시험장 실행 불가(참고용)
 *            오프라인 대체: CH15_01_DHT22_Serial + _EXTRA_자체제작/CH15_X02_ModemSleep_LED_Basic (AP 없이 모뎀 수면 시연)
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, DHTPin, 주기(10000)
 * 원본 대비: 교재판 로직 그대로. ssid/password 자리표시자, "WiFiconnected to " → "WiFi connected to ",
 *            loop 주석 "//1초가 지났는지 체크"(원문 주석 오류, 값은 10000) → "10초".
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
const int DHTPin=13;        // D7 DHT 센서에 연결된 핀 번호 변수 정의 (강의판 12 = D6)
// ===== [수정 구간 끝] =====
#define DHTType DHT22     // DHT 타입 결정 DHT 22
DHT dht(DHTPin, DHTType); // DHT 인스턴스 생성

char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수
unsigned long lastTime=0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수

// 모뎀 수면모드 시작
void modemSleepBegin() {
  WiFi.disconnect(); // WiFi AP 연결 해제
  WiFi.forceSleepBegin(); // WiFi 종료
  delay(10); // WiFi가 종료될 때까지 대기
}

// 모뎀 수면모드에서 깨어나 일반모드로 복귀
 void modemSleepWake() {
  WiFi.forceSleepWake();  // WiFi 실행
  setup_wifi();  //WiFi 연결
}

// 초기화: DHT, WiFi, MQTT 등록 후 모뎀 수면 시작
void setup() {
  pinMode(DHTPin, INPUT); // DHT 센서를 입력으로 설정
  Serial.begin(115200);  // 통신속도 설정
  dht.begin(); //DHT 센서 초기화
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록

  modemSleepBegin(); // 모뎀 수면모드 시작
}

// 반복: 10초마다 깨어나 발행 후 다시 모뎀 수면
void loop() {
  if(millis()-lastTime>=10000) { //10초가 지났는지 체크 (원문 주석 "1초"는 오류)
     lastTime=millis(); // 현재시간을 이전시간에 저장

     modemSleepWake(); // 모뎀 수면에서 깨어나기 (일반 모드로 복귀)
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

     // 모뎀 수면 시작
     Serial.println("Modem sleep으로 들어감");
     delay(300); // 지연 필요
     modemSleepBegin(); // 모뎀 수면 시작
  }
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
  Serial.println(WiFi.localIP()); //AP에 의해 ESP 모듈에 할당된 IP 출력
}

// 토픽 종류(Temp/Humi)에 맞게 메시지 발행
void publishMessage(String HumiTemp, String message) {
   message.toCharArray(publishPayload,message.length()+1); // String을 문자배열로 변환
   Serial.print("Publish message: ");
   Serial.println(publishPayload);

   if (HumiTemp== "Humi" ) {
      client.publish(outTopicHumi, publishPayload); // 토픽에 대한 메시지 발행
   }
   else if (HumiTemp== "Temp" ){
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
