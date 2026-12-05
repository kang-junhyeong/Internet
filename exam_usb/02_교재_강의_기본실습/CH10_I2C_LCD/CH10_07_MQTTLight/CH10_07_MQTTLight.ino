/*
 * ==================================================================
 * 코드명   : CH10_07_MQTTLight
 * 분류     : [수업] 강의 p.41~51 / 교재 10.6절 실험 10-6(두 번째) 기반 (원문 오류 수정)
 * 구현 기능: 2초마다 BH1750 조도를 wireSensorCtrl() 로 읽어 MQTT 토픽 "nodeMCU/light" 에 발행
 * 장/주차  : 10장 I2C / 11주
 * 출처     : 강의 [11주] I2C통신 p.44~47, 교재 p.290~292
 *            original_code/CH10/CH10-07_MQTTLight_lec.txt, CH10-07_MQTTLight_book.txt
 * 준비 부품: NodeMCU 1, BH1750FVI 1, (스마트폰 MQTT Dash 앱: Gauge 0~300 lux, Line chart)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, Wire(코어 내장)
 * 핀 연결  : BH1750 VCC-3V, GND-GND, ADD-GND, SDA-D2(GPIO4), SCL-D1(GPIO5)
 * 시리얼   : 115200 bps
 * 입력 예시: (없음)
 * 예상 출력: illumination value : 295.83 / Publish message: 295.83
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). setup_wifi() 에서 접속될 때까지 멈춤.
 *            오프라인 대체: CH10_02_BH1750Serial(시리얼 출력) / CH10_04_BH1750LCD(LCD 출력). 원격 전송은 LoRa(04_LoRa_집중대비)로 교체
 *            시험에서는 wireSensorCtrl() 함수만 떼어 재사용할 것.
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, 주기
 * 원본 대비: ① strLux.toCharArray(publishPayload, strLux.length()) → length()+1
 *               (원본은 마지막 글자 잘림: "295.83" → "295.8")
 *            ② ssid/password "**********" → "your_ssid"/"your_password" 자리표시자
 *            그 외 강의판 그대로 (reconnect() 의 delay(5000) 블로킹도 원본 유지).
 * 검수 수정: (독립 검수 2026-12-05) 인터넷 없는 대체 스케치 경로 표기 추가 — 코드 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT로 Pub/Sub를 하는 라이브러리 삽입
#include <Wire.h>         //I2C 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";         //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커
// 토픽설정------------------------
const char* outTopic = "nodeMCU/light"; // 클라이언트 발행 토픽
const unsigned long INTERVAL = 2000;    // 발행 주기 2초
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient); // client 인스턴스 생성

unsigned long lastTime = 0;     // millis() 함수가 리턴한 이전 시간을 저장하는 변수
byte lightSensorAddress = 0x23; //7비트 조도센서 주소(ADD=GND)
byte lightSensorCmd = 0x10;     //continuously H-resolution mode 지정
byte readByte[2];               // 슬레이브 장치로부터 읽을 바이트를 저장할 변수 선언(최대2바이트)
char publishPayload[50];        // 발행 메시지 페이로드를 저장하는 변수 (char)

// WiFi 연결 → MQTT 서버 설정 → I2C 시작
void setup() {
  Serial.begin(115200); // 통신속도 설정
  setup_wifi();         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
  Wire.begin();         //I2C 객체 시작
}

// WiFi AP 에 접속 (접속될 때까지 대기)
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

// MQTT 연결 유지 + 주기적으로 조도 발행
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (millis() - lastTime > INTERVAL) { // 2초가 지났는지 확인
    lastTime = millis(); // 현재시간을 이전시간에 저장

    byte numReadByte = 2; // 슬레이브 장치로부터 읽을 바이트 수 설정
    // 조도센서로부터 조도 값을 읽어 오기 위한 함수 호출
    wireSensorCtrl(lightSensorAddress, lightSensorCmd, numReadByte, readByte);

    float lux = (readByte[0] * 256 + readByte[1]) / 1.2; // 조도 값 계산
    Serial.println("illumination value : " + (String)lux); // 시리얼 모니터에 문자열 출력

    String strLux = String(lux);
    strLux.toCharArray(publishPayload, strLux.length() + 1); // [수정] +1 (NUL 포함 크기)
    Serial.print("Publish message: ");
    Serial.println(publishPayload);
    client.publish(outTopic, publishPayload); // 토픽 발행(토픽에 대한 메시지 발행)
  }
}

// MQTT 브로커 재접속 (실패 시 5초 후 재시도)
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
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// 지정된 슬레이브로부터 바이트 수 만큼 데이터를 읽어오기 위한 함수 (★시험 재사용용)
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte) {

  Wire.beginTransmission(SensorAddress); //슬레이브 7비트 주소에 0(쓰기)을 붙인 값을 슬레이브에 전달
  Wire.write(SensorCmd); //커맨드를 슬레이브에 전달하기 위해 큐(버퍼)에 쓰기
  Wire.endTransmission(); //write() 함수에 의해 버퍼에 저장된 바이트를 전송

  Wire.requestFrom(SensorAddress, numByte); //마스터가 슬레이브에 numByte 수 만큼의 데이터 요청
  int i = 0; // 반복해서 데이터를 저장하기 위한 변수 초기값
  while (Wire.available()) { // 슬레이브로부터 온 데이터가 있는지 확인
    *(dataByte + i) = Wire.read(); // 슬레이브로부터 온 데이터를 읽음
    i++; // 다음 데이터를 저장하기 위해 1증가
  }
}
