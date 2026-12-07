#include <SoftwareSerial.h>

#define RxPin 12
#define TxPin 14           // LoRa=14(D5), HC-06=13(D7)
const long MOD_BAUD = 115200; // LoRa=115200, HC-06 초기=9600

SoftwareSerial modSerial(RxPin, TxPin);

void setup() {
  Serial.begin(115200);
  modSerial.begin(MOD_BAUD);
  Serial.println("AT Tester Ready!");
}

void loop() {
  if (modSerial.available()) Serial.write(modSerial.read());
  if (Serial.available())    modSerial.write(Serial.read());
}