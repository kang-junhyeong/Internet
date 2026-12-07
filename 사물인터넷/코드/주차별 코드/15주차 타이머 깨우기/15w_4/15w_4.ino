#include <ESP8266WiFi.h>
#include <time.h>
#include "DHT.h"

const char* ssid = "DICE_A411_01";
const char* password = "";

const char* NTP_server = "pool.ntp.org";
int GMTOffset = 60 * 60 * 9;
int daylightOffset = 0;
const String weekDays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
String DateTime;

const int DHTPin = 13;
#define DHTType DHT22
DHT dht(DHTPin, DHTType);

boolean ledState = HIGH;
unsigned long lastTime = 0;
int timeNum = 0;

void modemSleepBegin() {
  WiFi.disconnect();
  WiFi.forceSleepBegin();
  delay(10);
}

void modemSleepWake() {
  WiFi.forceSleepWake();
  setup_wifi();
}

void setup_wifi() {
  delay(10);
  WiFi.begin(ssid, password);
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, ledState);
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  configTime(GMTOffset, daylightOffset, NTP_server);
  dht.begin();

  modemSleepBegin();
}

void getDateTime(void) {
  time_t rawtime = time(nullptr);
  struct tm* timeinfor = localtime(&rawtime);

  String Date = (String)(timeinfor->tm_year + 1900) + "/" + (String)(timeinfor->tm_mon + 1) + "/";
  Date += (String)timeinfor->tm_mday;

  String Time = (String)timeinfor->tm_hour + ":";
  if (timeinfor->tm_min < 10) Time += "0";
  Time += (String)timeinfor->tm_min;
  Time += ":";
  if (timeinfor->tm_sec < 10) Time += "0";
  Time += (String)timeinfor->tm_sec;

  DateTime = Date + " " + Time;
}

void loop() {
  if (millis() - lastTime >= 1000) {
    lastTime = millis();
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);

    if (++timeNum == 20) {
      timeNum = 0;

      modemSleepWake();
      getDateTime();

      float h = dht.readHumidity();
      float t = dht.readTemperature();
      if (isnan(h) || isnan(t)) {
        Serial.println("DHT 센서 값을 읽는데 실패 !");
        return;
      }
      Serial.println("------------------------------");
      Serial.println("현재 날짜와 시간 :" + DateTime);
      Serial.println("Temperature: " + (String)t + " *C ");
      Serial.println("Humidity: " + (String)h + " %");

      Serial.println("Modem sleep 으로 들어감");
      delay(300);
      modemSleepBegin();
      Serial.println("------------------------------");
    }
  }
}