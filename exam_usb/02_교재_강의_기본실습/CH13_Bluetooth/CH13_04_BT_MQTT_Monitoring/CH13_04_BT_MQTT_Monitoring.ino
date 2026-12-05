/*
 * ==================================================================
 * 코드명   : CH13_04_BT_MQTT_Monitoring
 * 분류     : [수업] 교재 실험 13-4 기반 (중복 Serial.begin 제거, PWM 범위 명시)
 * 구현 기능: 스마트폰 BT 앱에서 "@LED#1!", "@RGB#255000000!" 로 LED/RGB 제어 +
 *            제어값을 MQTT 로 발행 (nodeMCU/BT/LED, nodeMCU/BT/Color) → PC MQTTBOX 로 모니터링
 * 장/주차  : 13장 블루투스 / 12주
 * 출처     : 교재 p.393~401 (실험 13-4, 그림 13.29~13.32)
 *            original_code/CH13/CH13-04_BT_MQTT_Monitoring_book.txt
 * 준비 부품: NodeMCU 1, HC-06 1, LED 1, 캐소드 공통 RGB LED 1, 1KΩ 4, 스마트폰, PC(MQTTBOX)
 * 라이브러리: SoftwareSerial, ESP8266WiFi(코어 내장), PubSubClient
 * 핀 연결  : HC-06 VCC-3.3V, GND-GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)
 *            LED D5(GPIO14)-1K-GND / RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0) 각 1K, COM=GND
 * 시리얼   : 시리얼 모니터 115200 bps / HC-06 38400 bps
 *            ※ 앱(Serial Bluetooth Terminal) Settings > Send > Newline 은 "None" 권장. CR+LF 이면 '!' 뒤의 \r\n 이
 *              다음 프레임 앞에 붙어 indexOf('@')==0 검사에 실패할 수 있음(연속 전송 시), 남은 \r\n 을 읽느라 1초 대기.
 * 입력 예시: (앱에서) @LED#1!   @RGB#255000000!
 * 예상 출력: @RGB#255000000 /  RGB OK / Publish message: 255000000
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + mqtt-dashboard.com:1883). BT 제어 부분만 참고.
 *            오프라인 대체: CH13_03_BT_SensorCtrl_Frame (같은 BT 제어, MQTT 발행 대신 시리얼 모니터 출력)
 * 수정할 곳: [시험 수정 구간] 검색 → SSID/비밀번호, 브로커, 토픽, 핀, BT 속도
 * 원본 대비: 1) setup()의 두 번째 Serial.begin(115200) 제거 (중복 호출)
 *            2) setup()에 analogWriteRange(255) 추가 (교재 RGB 값 0~255)
 *            3) ssid/password → "your_ssid"/"your_password" 자리표시자
 *            그 외 로직 원문 그대로 (toCharArray 는 원문이 이미 length()+1 로 올바름. GET 기능 없음)
 * 검수 수정: (독립 검수 2026-12-05) 인터넷 없는 대체 스케치 경로 표기 추가 — 코드 변경 없음
 * 검수 수정: (독립 검수 2026-12-05) 앱 줄 끝 설정 주의 문구 추가 — 코드 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입
#include <ESP8266WiFi.h>  // ESP8266 WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid= "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com"; //mqtt 브로커

// 토픽설정------------------------
const char* btLedTopic = "nodeMCU/BT/LED"; // 클라이언트 발행 토픽
const char* btColorTopic = "nodeMCU/BT/Color"; // 클라이언트 발행 토픽

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정
const long BT_BAUD = 38400; // [실험 13-1]에서 설정된 통신속도

const int ledPin=14;   // D5 LED에 연결된 핀 번호 변수 정의
const int rLedPin= 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin= 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin= 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient); // 생성된 TCP 클라이언트를 이용하여
                                // MQTT 클라이언트 인스턴스 생성
char publishPayload[50]; // 발생 메시지 페이로드를 저장하는 변수

SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

boolean catchFrame=false; // BT로부터 온 수신 프레임 수신 여부를 결정하는 변수
String frameStr;   // 수신 프레임 포맷에 해당하는 문자열을 저장하는 변수 선언
String sensorName; // 센서명에 해당하는 문자열을 저장하는 변수 선언
String sensorValue; // 센서명에 해당하는 센서 제어값을 저장하는 변수 선언

// WiFi 접속 (접속될 때까지 대기)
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

void setup() {
  pinMode(ledPin, OUTPUT); // LED를 출력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(BT_BAUD); // BT와 시리얼 개방, [실험 13-1]에서 설정된 통신속도로 설정
  analogWriteRange(255); // [추가] PWM 범위 0~255 명시

  digitalWrite(ledPin, LOW);   //LED에 LOW 출력
  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력

  // [수정] 원문의 두 번째 Serial.begin(115200); 은 중복이라 제거
  setup_wifi(); //wifi 네트워크 접속
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// 제어 종류(state)에 맞는 토픽으로 제어값(message) 발행
void publishMessage(String state, String message) {
   message.toCharArray(publishPayload,message.length()+1); // String을 문자배열로 변환
   Serial.print("Publish message: ");
   Serial.println(publishPayload);

   if (state == "LED" ) {
      client.publish(btLedTopic, publishPayload); // 토픽에 대한 메시지 발행
   }
   else if (state == "RGB" ){
      client.publish(btColorTopic, publishPayload); // 토픽에 대한 메시지 발행
   }
}

// 센서명에 따라 LED / RGB 제어 후 MQTT 발행
void FrameAnalysis() {
   if (sensorName == "LED") { // 센서명이 LED인지 확인
     Serial.println(" LED OK"); // 시리얼 모니터에 문자열 출력
     int data = sensorValue.toInt(); //센서 제어 값을 가져옴

     switch (data) { // 읽어온 데이터에 따라 분기
      case 0 :
        digitalWrite(ledPin, LOW); // LED 끄기
        break;
      case 1 :
        digitalWrite(ledPin, HIGH); // LED 켜기
        break;
     }
     publishMessage("LED", sensorValue); // 메시지 발행
   }
   else if  (sensorName == "RGB") { // 센서명이 RGB인지 확인
     Serial.println(" RGB OK"); // 시리얼 모니터에 문자열 출력
     int redValue = sensorValue.substring(0,3).toInt(); // red 값을 가져옴
     int greenValue = sensorValue.substring(3,6).toInt(); // green 값을 가져옴
     int blueValue = sensorValue.substring(6).toInt(); // blue 값을 가져옴

     analogWrite(rLedPin, redValue);     //rLED에 red값 출력
     analogWrite(gLedPin, greenValue);  //gLED에 green값 출력
     analogWrite(bLedPin, blueValue);   //bLED에 blue값 출력
     publishMessage("RGB", sensorValue); // 메시지 발행
   }
}

// MQTT 브로커 재접속 (발행 전용이라 subscribe 없음)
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
    }
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// MQTT 연결 유지 + BT 프레임 수신·처리
void loop() {
  if (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (Serial3.available()>0) { // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    frameStr=Serial3.readStringUntil('!'); // 수신버퍼에서 '!' 문자까지 문자열을 읽어
                                           // 문자열 변수에 저장
    if(frameStr.indexOf('@') == 0) catchFrame=true; // 읽어들인 문자열이 시작문자로
                 // 시작하였는지 확인하고 확인되었으면 전송 프레임 수신을 설정
  }

  if(catchFrame == true) { //BT로부터 온 수신 프레임이 정상적으로 수신되었는지 확인
    Serial.println(frameStr); // 시리얼 모니터에 수신 프레임 출력
    // 센서명을 읽어 냄
    sensorName = frameStr.substring(frameStr.indexOf('@')+1,frameStr.indexOf('#'));
    sensorValue= frameStr.substring(frameStr.indexOf('#')+1); //센서값 읽어 냄
    FrameAnalysis(); // 프레임 분석 함수 호출
    catchFrame=false; //BT로부터 온 수신 프레임 분석을 종료하고 초기화
  }
}
