#include <SoftwareSerial.h>

#define RxPin 12  // D6(GPIO12) <- BT TX
#define TxPin 13  // D7(GPIO13) -> BT RX
SoftwareSerial Serial3(RxPin, TxPin);

const long BT_BAUD = 9600;  // ★ 문제 조건에 맞게 수정 (초기 9600 / 과제 57600 등) ★

void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  Serial.println("Bluetooth Ready !!");
}

void loop() {
  // 1. 블루투스 -> PC (줄바꿈 기준)
  if (Serial3.available()) {
    String btMsg = Serial3.readStringUntil('\n');
    btMsg.trim();
    Serial.println("[BT 수신] " + btMsg);

    // ★ 여기에 BT 수신 명령 처리 작성 ★
  }

  // 2. PC -> 블루투스
  if (Serial.available()) {
    String pcMsg = Serial.readStringUntil('\n');
    pcMsg.trim();
    Serial3.println(pcMsg);
    Serial.println("[PC->BT] " + pcMsg);
  }
}