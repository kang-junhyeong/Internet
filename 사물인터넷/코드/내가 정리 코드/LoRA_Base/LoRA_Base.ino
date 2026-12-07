#include <SoftwareSerial.h>

#define RxPin 12  // D6(GPIO12) <- LoRa TXD
#define TxPin 14  // D5(GPIO14) -> LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);

// ★ 시험 문제에 맞게 여기 4줄만 수정 ★
const String MY_ADDR     = "1183";       // 내 LoRa 주소
const String TARGET_ADDR = "1184";       // 상대 LoRa 주소
const String LORA_BAND   = "920900000";  // 주파수 (920.9MHz = 920900000)
const String LORA_NETID  = "6";          // 네트워크 ID

#define DEBUG true

// AT 커맨드 전송 및 응답 출력 함수
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  unsigned long time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// ★ LoRa로 문자열 전송할 때 이 함수만 호출: loraSend("보낼내용"); ★
void loraSend(String msg) {
  String cmd = "AT+SEND=" + TARGET_ADDR + "," + String(msg.length()) + "," + msg + "\r\n";
  Serial2.print(cmd);
  Serial.print("LoRa 송신: " + cmd);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);

  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 500, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=" + LORA_BAND + "\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + MY_ADDR + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + LORA_NETID + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

void loop() {
  // 1. LoRa 수신 처리 (+RCV=송신주소,길이,데이터,RSSI,SNR)
  if (Serial2.available()) {
    String rcvString = Serial2.readStringUntil('\n');
    rcvString.trim();

    if (rcvString.startsWith("+RCV=")) {
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);

      String txAddr = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLen = rcvString.substring(c1 + 1, c2);
      String rxData = rcvString.substring(c2 + 1, c3);

      Serial.println("수신 [" + txAddr + "]: " + rxData);

      // ★ 여기에 수신 데이터(rxData) 처리 코드 작성 ★
    }
  }

  // 2. PC 시리얼 입력 -> LoRa 전송 (줄바꿈 옵션: 새줄 또는 Both NL & CR)
  if (Serial.available()) {
    String pcCmd = Serial.readStringUntil('\n');
    pcCmd.trim();
    if (pcCmd.length() > 0) {
      loraSend(pcCmd);
    }
  }
}