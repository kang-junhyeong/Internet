#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

const char* ssid = "DICE_A411_01";
const char* password = "";

const char* mqtt_server = "mqtt-dashboard.com";
const char* outTopicTemp = "pgt3925/DHT/Temp";
const char* outTopicHumi = "pgt3925/DHT/Humi";

WiFiClient espClient;
PubSubClient client(espClient);

const int DHTPin = 13;
#define DHTType DHT22
DHT dht(DHTPin, DHTType);

char publishPayload[50];
unsigned long lastTime = 0;

void modemSleepBegin() {
  WiFi.disconnect();
  WiFi.forceSleepBegin();
  delay(10);
}

void modemSleepWake() {
  WiFi.forceSleepWake();
  setup_wifi();
}

void setup() {
  pinMode(DHTPin, INPUT);
  Serial.begin(115200);
  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, 1883);

  modemSleepBegin();
}

void loop() {
  if (millis() - lastTime >= 10000) {
    lastTime = millis();

    modemSleepWake();
    if (!client.connected()) {
      reconnect();
    }
    client.loop();

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      Serial.println("DHT 센서 값을 읽는데 실패 !");
      return;
    }
    Serial.println();
    Serial.println("Temperature: " + (String)t + " *C ");
    Serial.println("Humidity: " + (String)h + " %");

    String tString = String(t);
    publishMessage("Temp", tString);
    String hString = String(h);
    publishMessage("Humi", hString);

    Serial.println("Modem sleep으로 들어감");
    delay(300);
    modemSleepBegin();
  }
}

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
  Serial.println("WiFiconnected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void publishMessage(String HumiTemp, String message) {
  message.toCharArray(publishPayload, message.length() + 1);
  Serial.print("Publish message: ");
  Serial.println(publishPayload);

  if (HumiTemp == "Humi") {
    client.publish(outTopicHumi, publishPayload);
  } else if (HumiTemp == "Temp") {
    client.publish(outTopicTemp, publishPayload);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}