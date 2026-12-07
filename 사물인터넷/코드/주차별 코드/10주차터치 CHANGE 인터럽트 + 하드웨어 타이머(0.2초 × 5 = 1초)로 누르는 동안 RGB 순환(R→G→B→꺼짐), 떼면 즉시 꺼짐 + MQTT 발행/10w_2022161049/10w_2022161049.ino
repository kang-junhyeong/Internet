#include <ESP8266WiFi.h>   // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>  // MQTT로 Pub/Sub를 하는 라이브러리 삽입

const int rLedPin = 5;
const int gLedPin = 4;
const int bLedPin = 0;

const int touchPin = 2;                          // D4 PIR 센서가 연결된 핀 번호 정의
const char* ssid = "DICE_A411_01";               //WiFi 네트워크 이름 넣기
const char* password = "";                       // WiFi 네트워크 비번 넣기
const char* mqtt_server = "mqtt-dashboard.com";  //mqtt 브로커
// 토픽설정------------------------

const char* outTopicLedState = "pgt3925/ledState/pig";

const bool COMMON_CATHODE = true;

volatile int timerTickCount = 0;
volatile int ledState = 0;
volatile bool stateChanged = false;
volatile bool isTouched = false;

WiFiClient espClient;
PubSubClient client(espClient);  // client 인스턴스 생성
char publishPayload[50];         // 발생 메시지 페이로드를 저장하는 변수


void setRGB(bool r, bool g, bool b) {
  if (COMMON_CATHODE) {
    digitalWrite(rLedPin, r ? HIGH : LOW);
    digitalWrite(gLedPin, g ? HIGH : LOW);
    digitalWrite(bLedPin, b ? HIGH : LOW);
  } else {
    digitalWrite(rLedPin, r ? LOW : HIGH);
    digitalWrite(gLedPin, g ? LOW : HIGH);
    digitalWrite(bLedPin, b ? LOW : HIGH);
  }
}


void setup() {
  pinMode(touchPin, INPUT);  // PIR 센서를 입력으로 설정
  // 하드웨어 인터럽트 사용, ISR 지정, 상승에지에서 인터럽트 발생
  setRGB(false, false, false);
  attachInterrupt(digitalPinToInterrupt(touchPin), detectsMovement, CHANGE);
  pinMode(rLedPin, OUTPUT);    // LED 핀 출력 설정
  digitalWrite(rLedPin, LOW);  // LED off
  pinMode(gLedPin, OUTPUT);    // LED 핀 출력 설정
  digitalWrite(gLedPin, LOW);  // LED off
  pinMode(bLedPin, OUTPUT);    // LED 핀 출력 설정
  digitalWrite(bLedPin, LOW);  // LED off
  Serial.begin(115200);        // 통신속도 설정
  timer1_isr_init();
  timer1_attachInterrupt(onTimerISR);
  timer1_disable();
  setup_wifi();                         // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);  // MQTT 서버 연결 정보 등록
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
  Serial.println(WiFi.localIP());  //DHCP에 의해 ESP 모듈에 할당죈 IP 출력
}
// 움직임이 감지되면 호출되는 하드웨어 인터럽트 서비스 루틴(ISR), 타이머 시작
ICACHE_RAM_ATTR void detectsMovement() {
  int sensorVal = digitalRead(touchPin);

  if (sensorVal == LOW) {
    isTouched = true;
    timerTickCount = 0;
    ledState = 1;
    stateChanged = true;
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);
    timer1_write(1000000);
  } else {
    isTouched = false;
    timer1_disable();
    ledState = 0;
    stateChanged = true;
  }
}


ICACHE_RAM_ATTR void onTimerISR() {
  if (!isTouched) return;

  timerTickCount++;
  if (timerTickCount >= 5) {
    timerTickCount = 0;
    ledState++;
    if (ledState > 4) {
      ledState = 1;
    }
    stateChanged = true;
  }
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (stateChanged) {
    stateChanged = false;
    const char* colorText = "";

    switch (ledState) {
      case 1:
        setRGB(true, false, false);
        colorText = "RED";
        break;
      case 2:
        setRGB(false, true, false);
        colorText = "GREEN";
        break;
      case 3:
        setRGB(false, false, true);
        colorText = "BLUE";
        break;
      case 4:
      case 0:
      default:
        setRGB(false, false, false);
        colorText = "꺼짐";
        break;
    }
    Serial.print("LED 상태: ");
    Serial.print("colorText");
    client.publish(outTopicLedState, colorText);
  }
}
void reconnect() {
  while (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";       // 클라이언트 Id
    clientId += String(random(0xffff), HEX);  // 클라이언트 Id에 램덤 숫자 추가
    if (client.connect(clientId.c_str())) {   // 클라이언트 연결을 성공하였다면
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