/*
 * ==================================================================
 * 코드명   : T12_01_MQTT_LCD_TextInput
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 12주(1) "MQTT 통신을 활용한 I2C 문자 LCD 제어" 원형(MQTT) 풀이
 * 구현 기능: MQTT 앱 Text Input 에서 "문자열 행(1~2) 열(1~16)" 을 토픽 nodeMCU/lcdText 로 발행 →
 *            NodeMCU 가 구독해서 LCD 해당 위치에 표시. GetLight / GetTemp / GetHumi 는 조도·온도·습도 측정값을 표시.
 *            처리 결과("LCD 1행 2열 : koreatech")를 토픽 nodeMCU/lcdLog 로 발행 (앱 Text Log 패널로 확인)
 *            추가 명령: clear
 * 장/주차  : 10장 I2C + 3장 MQTT (+6장 DHT22) / 과제 12주(1) (task/12.png)
 * 출처     : survey/TASKS.md 12.png, original_code/CH12/CH12-06 (callback/subscribe 구조), original_code/CH03 (setup_wifi, reconnect,
 *            publishMessage), original_code/CH10/CH10-07 wireSensorCtrl(), T12_02_Serial_LCD_TextRowCol 의 processLcdCommand()
 * 준비 부품: NodeMCU 1, I2C 16x2 LCD(0x27) 1, BH1750FVI 1, DHT22 1, 스마트폰 MQTT 앱(IoT MQTT Panel 등: Text Input + Text Log)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, Wire, LiquidCrystal I2C, DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : LCD·BH1750 SDA-D2(GPIO4), SCL-D1(GPIO5), VCC-3V3/VIN, GND-GND, BH1750 ADD-GND / DHT22 DATA-D7(GPIO13)
 * 시리얼   : 115200 bps (로그 출력용. 시리얼로 같은 명령을 쳐도 처리 — 줄 끝 "새 줄")
 * 입력 예시: (앱 Text Input → 토픽 nodeMCU/lcdText) koreatech 1 2 / GetLight 1 0 / GetTemp 2 3 / GetHumi 1 2 / clear
 * 예상 출력: Message arrived [nodeMCU/lcdText] koreatech 1 2 → LCD 1행 2열 : koreatech
 *            Publish message: LCD 1행 2열 : koreatech  (앱 Text Log 에 표시)
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). 시험장에서는 T12_02(시리얼) 또는 T12_03(LoRa) 사용.
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽, CLEAR_BEFORE, SHOW_UNIT, ZERO_BASED
 *            [시험 수정 구간: 명령 처리] → 키워드 추가
 * 원본 대비: 해당 없음(자체 작성). "GetLight 1 0" 의 열 0 은 1열로 처리(형식 1~16 과 모순 → 거부하지 않고 첫 칸으로).
 *            MQTT 페이로드는 길이(length)만큼만 읽어 String 으로 만든 뒤 처리(NUL 종료 안 됨 주의).
 * 검증 상태: (검수 수정: setup 에서 BH1750 측정 미리 시작 — 첫 GetLight 0 lx 방지) 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>       // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>      // MQTT 로 Pub/Sub 를 하는 라이브러리 삽입
#include <Wire.h>              // I2C 라이브러리 삽입
#include <LiquidCrystal_I2C.h> // LCD 라이브러리 삽입
#include "DHT.h"               // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
const char* ssid = "your_ssid";                 // WiFi 네트워크 이름
const char* password = "your_password";         // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; // mqtt 브로커
const char* inTopic = "nodeMCU/lcdText";        // 구독 토픽 (앱 Text Input 이 발행)
const char* outTopic = "nodeMCU/lcdLog";        // 발행 토픽 (앱 Text Log 가 구독)
#define lcdAddress 0x27               // LCD 주소 (안 되면 0x3F)
#define lcdColumns 16                 // 열의 수
#define lcdRows 2                     // 행의 수
const int DHTPin = 13;                // D7 DHT22 DATA
#define DHTType DHT22                 // DHT 타입
byte lightSensorAddress = 0x23;       // BH1750 주소(ADD=GND)
byte lightSensorCmd = 0x10;           // continuously H-resolution mode
const boolean CLEAR_BEFORE = false;   // true: 표시할 때마다 lcd.clear()
const boolean SHOW_UNIT = true;       // true: 값 뒤에 lx / °C / % 붙임
const boolean ZERO_BASED = false;     // true: 행 0~1, 열 0~15 형식으로 해석
const int SPACE_PAD = 2;              // 표시 뒤 덮어쓸 공백 수
String InitMessage = "MQTT LCD";      // 시작 메시지
// ===== [수정 구간 끝] =====

WiFiClient espClient;
PubSubClient client(espClient);       // client 인스턴스 생성
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);
DHT dht(DHTPin, DHTType);
byte readByte[2];                     // 조도센서에서 읽은 2바이트
char publishPayload[80];              // 발행 메시지 페이로드 (char)

// 지정된 슬레이브로부터 바이트 수 만큼 데이터를 읽어오기 위한 함수 (CH10-07 원문)
void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte) {
  Wire.beginTransmission(SensorAddress);
  Wire.write(SensorCmd);
  Wire.endTransmission();
  Wire.requestFrom(SensorAddress, numByte);
  int i = 0;
  while (Wire.available()) {
    *(dataByte + i) = Wire.read();
    i++;
  }
}

// 조도 문자열
String getLightString() {
  readByte[0] = 0; readByte[1] = 0;
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte);
  float lux = (readByte[0] * 256 + readByte[1]) / 1.2;
  return String(lux, 1) + (SHOW_UNIT ? "lx" : "");
}

// 온도 문자열 (실패 시 "Err")
String getTempString() {
  float t = dht.readTemperature();
  if (isnan(t)) return "Err";
  String s = String(t, 1);
  if (SHOW_UNIT) { s += (char)223; s += "C"; }   // LCD '°'
  return s;
}

// 습도 문자열 (실패 시 "Err")
String getHumiString() {
  float h = dht.readHumidity();
  if (isnan(h)) return "Err";
  return String(h, 1) + (SHOW_UNIT ? "%" : "");
}

// "문자열 행 열" 명령 처리 → 결과 설명 문자열 (T12_02 와 같은 함수)
String processLcdCommand(String StringPayload) {
  StringPayload.trim();
  if (StringPayload.length() == 0) return "";
  if (StringPayload.equalsIgnoreCase("clear")) {
    lcd.clear();
    return "LCD clear";
  }
  int sndBlank = StringPayload.lastIndexOf(' ');
  int fstBlank = (sndBlank > 0) ? StringPayload.lastIndexOf(' ', sndBlank - 1) : -1;
  if (fstBlank < 1) return "형식 오류 (예: koreatech 1 2)";
  String text = StringPayload.substring(0, fstBlank);
  String rowStr = StringPayload.substring(fstBlank + 1, sndBlank);
  String colStr = StringPayload.substring(sndBlank + 1);
  text.trim();
  if (rowStr.length() == 0 || colStr.length() == 0 || !isDigit(rowStr.charAt(0)) || !isDigit(colStr.charAt(0)))
    return "행/열은 숫자 (예: koreatech 1 2)";
  int row = rowStr.toInt();
  int col = colStr.toInt();
  if (ZERO_BASED) { row = row + 1; col = col + 1; }
  if (row == 0) row = 1;
  if (col == 0) col = 1;                              // "GetLight 1 0" → 1열
  if (row > lcdRows) return "행은 1~" + String(lcdRows);
  if (col > lcdColumns) return "열은 1~" + String(lcdColumns);

  // ===== [시험 수정 구간: 명령 처리] =====
  String showText;
  if (text.equalsIgnoreCase("GetLight")) showText = getLightString();
  else if (text.equalsIgnoreCase("GetTemp")) showText = getTempString();
  else if (text.equalsIgnoreCase("GetHumi")) showText = getHumiString();
  else showText = text;
  // ===== [명령 처리 끝] =====

  int room = lcdColumns - (col - 1);
  String padded = showText;
  for (int i = 0; i < SPACE_PAD; i++) padded += " ";
  if ((int)padded.length() > room) padded = padded.substring(0, room);
  if (CLEAR_BEFORE) lcd.clear();
  lcd.setCursor(col - 1, row - 1);
  lcd.print(padded);
  return "LCD " + String(row) + "R " + String(col) + "C : " + showText;   // 앱 로그용(영문 표기)
}

// String 메시지를 char 배열로 바꿔 outTopic 으로 발행
void publishMessage(String message) {
  message.toCharArray(publishPayload, sizeof(publishPayload));   // 80바이트 넘으면 잘림
  Serial.print("Publish message: ");
  Serial.println(publishPayload);
  client.publish(outTopic, publishPayload);
}

// 구독 메시지 수신 시 호출 (교수님 CH12-06 구조)
void callback(char* topic, byte* payload, unsigned int length) {
  String StringPayload = "";
  for (unsigned int i = 0; i < length; i++) StringPayload += (char)payload[i];   // 길이만큼만 읽기
  Serial.println("Message arrived [" + String(topic) + "] " + StringPayload);
  if ((String)topic == inTopic) {                  // 구독 토픽 확인
    String result = processLcdCommand(StringPayload);
    Serial.println(" -> " + result);
    if (result.length() > 0) publishMessage(result);
  }
}

// WiFi STA 모드로 AP 에 접속 (접속될 때까지 대기)
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// 브로커 재접속 + 구독 (실패 시 5초 후 재시도)
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
      client.subscribe(inTopic);                   // 구독할 토픽 지정
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  dht.begin();
  wireSensorCtrl(lightSensorAddress, lightSensorCmd, 2, readByte); // 검수 수정: BH1750 연속 측정 미리 시작
  delay(180);              // 첫 측정(H-res 최대 180ms) 대기 → 첫 GetLight 가 0 lx 로 나오는 것 방지
  lcd.init();
  lcd.backlight();
  lcd.print(InitMessage);
  setup_wifi();                                  // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883);           // MQTT 서버 연결 정보 등록
  client.setCallback(callback);                  // 구독 메시지 처리 함수 지정
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();                                 // 수신 메시지 처리 + 연결 유지

  if (Serial.available()) {                      // (보조) 시리얼에서도 같은 명령 처리
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) Serial.println(" -> " + processLcdCommand(s));
  }
}
