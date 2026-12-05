/*
 * ==================================================================
 * 코드명   : CH14_07_LoRa_MQTT_Gateway
 * 분류     : [수업] 강의 [MQTT 실습] / 교재 실험 14-4 게이트웨이 기반 (원문 오류 수정)
 * 구현 기능: 게이트웨이(주소 116). LoRa로 받은 +RCV의 데이터(Payload)를
 *            MQTT 토픽 "nodeMCU/LoRa/Text"로 발행 → 스마트폰 MQTT Dashboard Text 위젯에 표시
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 강의 p.40~50 / 교재 p.440~448, original_code/CH14/CH14-07_MqttLoRaGateway_lec.txt, _book.txt
 * 준비 부품: NodeMCU 2, RYLR896 2, 스마트폰(MQTT Dashboard 앱)
 *            (엔드 노드는 CH14_03_LoRa_Tx_SimpleMessage 그대로 사용)
 * 라이브러리: ESP8266WiFi(코어), PubSubClient, SoftwareSerial(코어)
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 (입력 없음)
 * 입력 예시: 없음 (엔드 노드가 2초마다 송신)
 * 예상 출력: [로라 통신을 통한 수신 데이터 스트링] / +RCV=115,22,Welcome to Koreatech 6,-38,42 /
 *            Rx Data (Payload) : Welcome to Koreatech 6 / Publish message: Welcome to Koreatech 6
 * 인터넷   : 필요 — WiFi + MQTT 브로커(test.mosquitto.org:1883). 시험장 실행 불가(참고용)
 *            오프라인 대체: CH14_04_LoRa_Rx_SimpleMessage(게이트웨이 116, 수신 데이터를 시리얼 모니터에 출력) / CH14_06_LoRa_BiDir_Gateway
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽
 * 원본 대비: (1) 강의판 reconnect()의 client.subscribe(inTopic); — inTopic 미선언 컴파일 오류 → 주석 처리
 *                (게이트웨이는 구독하지 않음. 교재판에도 이 줄 없음)
 *            (2) 브로커: 강의판은 mqtt-dashboard.com 이 활성, test.mosquitto.org 가 주석인데 대시보드는
 *                mosquitto.org 에 연결 → 교재판처럼 test.mosquitto.org 를 활성으로 바꿈 (주석 교체만)
 *            (3) publishPayload[50] → [241], toCharArray 길이 인수를 sizeof(publishPayload)로
 *                (LoRa 최대 240바이트. 원본은 49자 초과 시 버퍼 넘침)
 *            (4) ssid/password 를 "your_ssid"/"your_password" 자리표시자로.
 *            참고: 강의 p.50 대시보드 화면의 토픽 "nodeMCU/LoRA/Text"(A 대문자)는 코드와 다름 → 코드대로 입력.
 * 검수 수정: (독립 검수 2026-12-05) 인터넷 없는 대체 스케치 경로 표기 추가 — 코드 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14 // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin); // SoftwareSerial 객체 생성

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid"; //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번

const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커   (교재판·대시보드와 같은 브로커)
//const char* mqtt_server = "mqtt-dashboard.com"; //mqtt 브로커 (강의판 원래 활성 줄)

// 토픽설정------------------------
const char* outTopicText = "nodeMCU/LoRa/Text"; // 클라이언트 발행 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

#define DEBUG true // LoRa 응답 디버깅 용도
String rcvString=""; // LoRa 모듈로 부터 수신된 문자열을 저장하는 변수 선언
char publishPayload[241]; // 발행 메시지 페이로드를 저장하는 변수 (원본 50 → LoRa 최대 240 + 널문자)

// 초기화: LoRa 설정(주소 116) → WiFi 연결 → MQTT 서버 등록
void setup() {
  Serial.begin(115200);  // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200); // LoRa 모듈과 소프트웨어 시리얼 개방, 통신속도는 초기값(115200)으로 설정

  // ===== [시험 수정 구간: LoRa 설정] =====
  sendData("AT\r\n",300,DEBUG); // LoRa 모듈 테스트
  sendData("AT+RESET\r\n",300,DEBUG); // 모듈리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n",300,DEBUG); // RF 파라미터 설정
  sendData("AT+BAND=920900000\r\n",300,DEBUG); // RF 주파수를 920.9MHz로 설정
  sendData("AT+ADDRESS=116\r\n",300,DEBUG); // 모듈 주소 설정 (116)
  sendData("AT+NETWORKID=6\r\n",300,DEBUG); // 네트워크 ID 설정
  // ===== [수정 구간 끝] =====
  Serial.println("LoRa Ready !!");
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// AT 명령을 보내고 timeout(ms) 동안 응답을 모아 반환 (debug면 모니터에 출력)
String sendData(String command, const int timeout, boolean debug) {
   String response = ""; //LoRa 모듈로부터 온 응답문자열 초기화
   Serial2.print(command); // LoRa 모듈에 커맨드 전송
   long int time = millis(); // 현재시간을 저장

   while( (time+timeout) > millis()) { //타임아웃기간동안 처리
     while(Serial2.available()) { //LoRa 모듈이 보낸 포트2 수신버퍼에 수신데이터가 있는지 확인
       char c = Serial2.read(); //버퍼에서 1바이트 읽어 오기
       response+=c; //응답문자열 만들기
     }
   }
   if(debug) { //디버그가 참이면
     Serial.print(response); // 응답문자열을 시리얼 모니터에 출력
   }
   return response; // 응답문자열 반환
}

// WiFi 공유기(AP)에 연결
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

// 반복: MQTT 연결 유지 + LoRa 수신 → 데이터 발행
void loop() {

  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
   reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if(Serial2.available()){ // LoRa 모듈이 보낸 포트2 수신버퍼에 수신 데이터가 있는지 확인
   rcvString = Serial2.readStringUntil('\n');
   Serial.println("----------------------------");
   Serial.println("[로라 통신을 통한 수신 데이터 스트링]");
   Serial.println(rcvString); //문자열 출력

   if(rcvString.startsWith("+RCV=")) { //읽어들인 문자열이 문자열 "+RCV="로 시작하는 확인
      int fstCommaPosi=rcvString.indexOf(","); // 첫번째 콤마 위치
      String TxAddress = rcvString.substring(rcvString.indexOf("=")+1,fstCommaPosi); //송신기 주소 ID 추출

      int sndCommaPosi=rcvString.indexOf(",", fstCommaPosi+1); //두번째 콤마 위치
      String dataLength = rcvString.substring(fstCommaPosi+1,sndCommaPosi);//데이터 길이 추출

      int thirdCommaPosi=rcvString.indexOf(",", sndCommaPosi+1); // 세번째 콤마 위치
      String rxData = rcvString.substring(sndCommaPosi+1,thirdCommaPosi); // 수신 데이터 추출

      Serial.println("Rx Data (Payload) : "+rxData); // 시리얼모니터에 수신데이터 출력
      Serial.println();
      Serial.println("[MQTT 메시지 전송 프로토콜을 사용하여 브로커에 메시지 전송]");
      publishMessage("text",rxData); // 토픽 발행
      Serial.println("----------------------------\n");
   }
  }
}

// MQTT 브로커에 연결될 때까지 재시도
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
   Serial.print("Attempting MQTT connection...");
   Serial.println(mqtt_server);

   // 랜덤 클라이언트 ID 생성
   String clientId = "ESP8266Client-"; // 클라이언트 Id
   clientId += String(random(0xffff), HEX); // 클라이언트 Id에 램덤 숫자 추가

   if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
     Serial.print("connected to");
     Serial.println(mqtt_server);
     // client.subscribe(inTopic); // [수정] 원본 줄: inTopic 미선언 → 컴파일 오류. 게이트웨이는 구독 불필요라 주석 처리

    } else {
     Serial.print("failed, rc=");
     Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
     Serial.println(" try again in 5 seconds");
     delay(5000); // 재시도하기 전 5초 대기
   }
  }
}

// 토픽 종류에 맞게 메시지 발행
void publishMessage(String topicKind, String message) {
   message.toCharArray(publishPayload, sizeof(publishPayload)); // 버퍼 크기까지만 복사
   Serial.print("Publish message: ");
   Serial.println(publishPayload);

   if (topicKind == "text" ) {
       client.publish(outTopicText, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
   }
}
