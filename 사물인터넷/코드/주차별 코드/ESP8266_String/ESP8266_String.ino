#include <ESP8266WiFi.h> // ESP8266WiFi 라이브러리 삽입

const char* ssid = "DICE_A411_01"; //WiFi 네트워크 이름
const char* password = ""; // WiFi 네트워크 비번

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
  Serial.println(WiFi.localIP()); //DHCP에 의해 ESP 모듈에 할당죈 IP 출력
}

void setup() {
  Serial.begin(115200); // 시리얼모니터와 통신속도 설정
  setup_wifi(); //wifi 네트워크 접속
} 

void loop() {

}