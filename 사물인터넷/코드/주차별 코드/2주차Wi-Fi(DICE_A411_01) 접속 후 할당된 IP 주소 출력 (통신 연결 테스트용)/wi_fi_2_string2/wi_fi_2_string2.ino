#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입

String StringPayload = "";  // 시리얼 모니터로부터 받은 문자열을 저장하는 변수

void setup() {
  Serial.begin(115200);
  Serial.println(F("\nESP8266 WiFi 스캔"));

  WiFi.mode(WIFI_STA);  // WiFi를 STA 모드로 설정
  WiFi.disconnect();    // 기존 AP 연결해지
  delay(100);
}

void loop() {

  if (Serial.available()) {                        //수신 버퍼에 수신 데이터가 있는지 확인
    StringPayload = Serial.readStringUntil('\n');  // 수신버퍼에서‘\n’ 까지 문자열을 읽어
                                                   //  ‘\n’ 문자전까지 문자열 변수에 저장
  }

  if (StringPayload == "Scan") {

    Serial.println(F(" WiFi 스캔 시작..."));
    int scanResult = WiFi.scanNetworks();  // 블로킹(끝날때까지 대기)

    if (scanResult == 0) {
      Serial.println(F("WiFi 네트워크가 없음"));
    } else if (scanResult > 0) {
      Serial.println((String)scanResult + " networks found:");

      for (int i = 0; i < scanResult; i++) {
        Serial.println((String)i + ":" + WiFi.SSID(i) + "," + (String)WiFi.RSSI(i) + "," + WiFi.BSSIDstr(i));
      }

      // RSSI가 최대인 네트워크 찾기
      int maxRSSIIndex = 0;
      int minRSSIIndex = 0;
      int maxRSSI = WiFi.RSSI(0);
      int minRSSI = WiFi.RSSI(0);
      for (int i = 1; i < scanResult; i++) {
        if (maxRSSI < WiFi.RSSI(i)) {
          maxRSSIIndex = i;
          maxRSSI = WiFi.RSSI(i);
        }
      }
      for (int j = 1; j < scanResult; j++) {
        if (minRSSI < WiFi.RSSI(j) and maxRSSI != WiFi.RSSI(j)) {
          minRSSIIndex = j;
          minRSSI = WiFi.RSSI(j);
        }
      }
      Serial.println();
      Serial.println("----- MAX RSSI AP ------");
      Serial.println("RSSI 첫번째 네트워크 이름 :" + WiFi.SSID(maxRSSIIndex) + " MAC주소: " + WiFi.BSSIDstr(maxRSSIIndex));
      Serial.println("RSSI 두번째 네트워크 이름 :" + WiFi.SSID(minRSSIIndex) + " MAC주소: " + WiFi.BSSIDstr(minRSSIIndex));
      Serial.println("-------------------------------");
    }
    StringPayload = "";  // 수신문자열 초기화
  }
}