#include <ESP8266WiFi.h>   // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>  // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <Wire.h>
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include "DHT.h"

#define lcdAddress 0x27 // lcd 주소 값
#define lcdColumns 16 // 열의 수
#define lcdRows 2 // 행의 수

byte lightSensorAddress = 0x23;                    // 7비트 조도센서 주소(0x00100011)
byte lightSensorCmd = 0x10;

byte numReadByte;                                  // 조도센서로부터 읽을 바이트 수를 저장하는 변수 선언
byte firstByte, secondByte;

const int DHTPin = 13;       // D7 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22 // DHT 타입 결정 (DHT 22)
DHT dht(DHTPin, DHTType); // DHT 인스턴스 생성

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows); // 인스턴스 생성
String InitMessage = "Welcome I2C LCD"; // 초기메시지
int col, row; // 시리얼 모니터로 입력받은 열, 행 값을 저장하는 변수
String message; // 시리얼 모니터로 입력받은 문자열을 저장하는 변수

const char* ssid = "DICE_A411_01";  // WiFi 네트워크 이름
const char* password = "";          // WiFi 네트워크 비번

const char* mqtt_server = "mqtt-dashboard.com";  // mqtt 브로커
const char* inTopicText = "pgt3925/textinput";

WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성
char publishPayload[50];

// 함수 선언
void setup_wifi();
void reconnect();
void callback(char* topic, byte* payload, unsigned int length);

void setup() {
  Wire.begin();
  lcd.init(); // lcd 초기화
  lcd.backlight(); // 백라이트 켜기
  lcd.print(InitMessage); // 초기메시지 문자열 출력

  Serial.begin(115200); // 시리얼 개방 및 통신속도 설정

  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
  client.setCallback(callback);
  client.setKeepAlive(20);

  pinMode(DHTPin, INPUT);
  Serial.println("DHT22 test!");
  dht.begin();  // DHT 센서 초기화
}

void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect();              // 연결되어 있지 않으면 연결 시도
  }
  client.loop();
}

void setup_wifi() {
  delay(10);                   // 10ms 대기
  WiFi.mode(WIFI_STA);         // WiFi를 STA모드로 설정
  WiFi.begin(ssid, password);  // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);                    // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);  // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  // DHCP에 의해 ESP 모듈에 할당된 IP 출력
}

void callback(char* topic, byte* payload, unsigned int length) {
  if (String(topic) == inTopicText) {
    String command = "";
    for (unsigned int i = 0; i < length; i++) {
      command += (char)payload[i];
    }
    command.trim(); // 수신 데이터 앞뒤 공백 제거

    Serial.print("수신된 명령 [");
    Serial.print(topic);
    Serial.print("] : ");
    Serial.println(command);

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // 1. 조도 센서 측정 커맨드 전달
    Wire.beginTransmission(lightSensorAddress);
    Wire.write(lightSensorCmd);                         // “continously H-resolution mode”을 나타내는 커맨드 전달
    Wire.endTransmission();                             // write() 함수에 의해 버퍼에 저장된 바이트를 전송
    numReadByte = 2;                                    // 슬레이브 장치로부터 읽을 바이트 수 설정
    Wire.requestFrom(lightSensorAddress, numReadByte);  // 마스터가 슬레이브에 바이트 수 만큼의 데이터 요청
    
    while (Wire.available() < 2)
      ;                                                 // 2바이트 수신대기

    // 2. 바이트 수신 후 계산 (순서 보정)
    firstByte = Wire.read();                           // 첫 번째 바이트를 읽음
    secondByte = Wire.read();                          // 두 번째 바이트를 읽음
    float lux = (firstByte * 256 + secondByte) / 1.2;  // 조도 값 계산

    String m = String(command);

    int fstBlank = m.indexOf(' '); // 첫 번째 공백 위치
    int sndBlank = m.indexOf(' ', fstBlank + 1); // 두 번째 공백 위치

    if (fstBlank == -1 || sndBlank == -1) {
      Serial.println("명령어 포맷 오류");
      return;
    }

    message = m.substring(0, fstBlank); // 문자열
    row = (m.substring(fstBlank + 1, sndBlank)).toInt(); // 행값 (1~2)
    col = (m.substring(sndBlank + 1)).toInt();           // 열값 (1~16)

    int targetRow = (row >= 1) ? (row - 1) : 0;
    int targetCol = (col >= 1) ? (col - 1) : 0;

    lcd.clear(); // LCD를 지우고 커서를 홈 위치 이동
    lcd.setCursor(targetCol, targetRow); // 보정된 커서 위치로 이동

    if (message == "GetLight") { // 빛
      lcd.print(String(lux)); // 메시지 출력
    }
    else if (message == "GetTemp") { // 온도
      lcd.print(String(t, 1)); // 메시지 출력
    }
    else if (message == "GetHumi") { // 습도
      lcd.print(String(h, 1)); // 메시지 출력
    }
    else {
      lcd.print(message); // 일반 문자열 출력
    }
  }
} // callback 종료 괄호 추가

void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 랜덤 숫자 추가

    if (client.connect(clientId.c_str())) {  // 클라이언트 연결을 성공하였다면
      Serial.print("connected to ");
      Serial.println(mqtt_server);
      client.subscribe(inTopicText);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());  // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000);  // 재시도하기 전 5초 대기
    }
  }
}