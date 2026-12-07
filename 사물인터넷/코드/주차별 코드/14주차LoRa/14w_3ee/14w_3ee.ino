#include <ESP8266WiFi.h>     // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>    // MQTT 클라이언트 라이브러리 삽입
#include <SoftwareSerial.h>  //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12                       // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 14                       // D5(GPIO14) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial2(RxPin, TxPin);  //SoftwareSerial 객체 생성

const char* ssid = "DICE_A411_01";      //WiFi 네트워크 이름
const char* password = "";  // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com";  //mqtt브로커

// 토픽설정-----------------------------------------
const char* outTopicText = "pgt3925/LoRa/Text";  // 클라이언트 발행 토픽

WiFiClient espClient;            // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient);  // 생성된 TCP 클라이언트를 이용하여
                                 // MQTT 클라이언트 인스턴스 생성

#define DEBUG true        // LoRa 응답 디버깅 용도
String rcvString = "";    // LoRa 모듈로부터 수신된 문자열을 저장하는 변수 선언
char publishPayload[50];  // 발생 메시지 페이로드를 저장하는 변수

void setup() {
  Serial.begin(115200);   // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial2.begin(115200);  // LoRa 모듈과 시리얼 개방, 통신속도는 115200으로 설정

  sendData("AT\r\n", 300, DEBUG);                     // LoRa 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);               // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);  // RF 파라미터 설정
  sendData("AT+BAND=921100000\r\n", 300, DEBUG);      // RF 주파수를 920.9MHz로 설정
  sendData("AT+ADDRESS=3926\r\n", 300, DEBUG);         // 모듈 주소 설정 (116)
  sendData("AT+NETWORKID=5\r\n", 300, DEBUG);         // 네트워크 ID 설정
  Serial.println("LoRaReady !!");
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
}

String sendData(String command, const int timeout, boolean debug) {
  String response = "";                  //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);                // LoRa 모듈에 커맨드 전송
  long int time = millis();              // 현재시간을 저장
  while ((time + timeout) > millis()) {  //타임아웃 기간 동안 처리
    while (Serial2.available()) {        //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
      char c = Serial2.read();           //버퍼에서 1바이트 읽어오기
      response += c;                     //응답 문자열 추가
    }
  }
  if (debug) {               //디버그가 참이면
    Serial.print(response);  // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;  // 응답 문자열 반환
}

void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA 모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);                    // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFiconnected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  //AP에 의해 ESP 모듈에 할당된 IP 출력
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();  //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (Serial2.available()) {  //수신버퍼에 수신 데이터가 있는지 확인 (LoRa로부터 수신)
    rcvString = Serial2.readStringUntil('\n');
    Serial.println("-------------------------");
    Serial.println("[로라 통신을 통한 수신 데이터 스트링]");
    Serial.println(rcvString);  //문자열 출력

    if (rcvString.startsWith("+RCV=")) {          //수신 문자열이 문자열 "+RCV="로 시작하는 확인
      int fstCommaPosi = rcvString.indexOf(",");  // 첫번째 콤마 위치
      //송신기 주소 ID 추출
      String TxAddress = rcvString.substring(rcvString.indexOf("=") + 1, fstCommaPosi);
      int sndCommaPosi = rcvString.indexOf(",", fstCommaPosi + 1);  //두번째 콤마 위치
      // 데이터 길이 추출
      String dataLength = rcvString.substring(fstCommaPosi + 1, sndCommaPosi);
      int thirdCommaPosi = rcvString.indexOf(",", sndCommaPosi + 1);  //세번째 콤마 위치
      // 수신 데이터 추출
      String rxData = rcvString.substring(sndCommaPosi + 1, thirdCommaPosi);

      Serial.println("Rx Data (Payload) : " + rxData);  //시리얼 모니터에 수신 데이터 출력
      Serial.println();
      Serial.println("[MQTT 메시지 전송 프로토콜을 사용하여 브로커에 메시지 전송]");
      publishMessage("text", rxData);  // 토픽 발행
      Serial.println("-------------------------\n");
    }
  }
}

void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 랜덤숫자 추가

    if (client.connect(clientId.c_str())) {  // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());  // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000);  // 재시도하기 전 5초 대기
    }
  }
}

void publishMessage(String topicKind, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  if (topicKind == "text") {
    client.publish(outTopicText, publishPayload);  // 토픽에 대한 메시지 발행
  }
}