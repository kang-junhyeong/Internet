#include <ESP8266WiFi.h>   // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>  // MQTT 클라이언트 라이브러리 삽입
#include <Wire.h>          // I2C 라이브러리 삽입

const char* ssid = "DICE_A411_01";      // WiFi 네트워크 이름
const char* password = "";  // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com";  // mqtt 브로커

// 토픽설정----------------------------------
const char* outTopic = "pgt3925/light";  // 클라이언트 발행 토픽

WiFiClient espClient;            // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient);  // 생성된 TCP 클라이언트를 이용하여 MQTT 클라이언트 인스턴스 생성

unsigned long lastTime = 0;      // millis() 함수가 리턴한 이전 시간을 저장하는 변수
byte lightSensorAddress = 0x23;  // 7비트 조도센서 주소(0x00100011)
byte lightSensorCmd = 0x10;      // continuously H-resolution mode 지정
byte readByte[2];                // 슬레이브 장치로부터 읽을 바이트를 저장할 변수 선언(최대 2바이트)
char publishPayload[50];         // 발행 메시지 페이로드를 저장하는 변수 (문자배열)

// 함수 프로토타입 선언 (선택 사항)
void setup_wifi();
void reconnect();
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte* dataByte);

void setup() {
  Serial.begin(115200);                 // 통신속도 설정
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
  Wire.begin();                         // I2C 객체 시작
}

void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA 모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력

  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  // AP에 의해 ESP 모듈에 할당된 IP 출력
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();  // 클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (millis() - lastTime > 2000) {  // 2초가 지났는지 확인
    lastTime = millis();             // 현재시간을 이전시간에 저장

    byte numReadByte = 2;  // 슬레이브 장치로부터 읽을 바이트 수 설정
    // 조도센서로부터 조도 값을 읽어오기 위한 함수 호출
    wireSensorCtrl(lightSensorAddress, lightSensorCmd, numReadByte, readByte);

    float lux = (readByte[0] * 256 + readByte[1]) / 1.2;    // 조도 값 계산
    Serial.println("illumination value : " + (String)lux);  // 시리얼 모니터에 문자열 출력

    String strLux = String(lux);
    strLux.toCharArray(publishPayload, strLux.length() + 1);  // String을 문자배열로 변환
    Serial.print("Publish message: ");
    Serial.println(publishPayload);
    client.publish(outTopic, publishPayload);  // 토픽에 대한 메시지 발행
  }
}

void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 봄덤숫자 추가

    if (client.connect(clientId.c_str())) {  // 클라이언트 연결을 성공하였다면
      Serial.print("connected to ");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());  // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000);  // 재시도하기 전 5초 대기
    }
  }
}

// 지정된 슬레이브로부터 바이트 수 만큼 데이터를 읽어오기 위한 함수
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte* dataByte) {
  // 슬레이브 7비트 주소에 0(쓰기)을 붙인 값을 슬레이브에 전달
  Wire.beginTransmission(SensorAddress);
  Wire.write(SensorCmd);   // 커맨드를 슬레이브에 전달하기 위해 버퍼에 쓰기
  Wire.endTransmission();  // write() 함수에 의해 버퍼에 저장된 바이트를 전송

  // 마스터가 슬레이브에 numByte 수 만큼 데이터 요청
  Wire.requestFrom((uint8_t)SensorAddress, (size_t)numByte);
  int i = 0;                        // 반복해서 데이터를 저장하기 위한 변수 초기값
  while (Wire.available()) {        // 슬레이브로부터 온 데이터가 있는지 확인
    *(dataByte + i) = Wire.read();  // 슬레이브로부터 온 데이터를 읽음
    i++;                            // 다음 데이터를 저장하기 위해 1증가
  }
}