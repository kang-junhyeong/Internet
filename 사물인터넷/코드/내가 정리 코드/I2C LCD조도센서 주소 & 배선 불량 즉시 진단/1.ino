#include <Wire.h>

void setup() {
  Wire.begin();  // 기본 SDA=D2(4), SCL=D1(5)
  Serial.begin(115200);
  Serial.println("\n=== I2C Scanner ===");
}

void loop() {
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("발견된 I2C 주소: 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println("I2C 장치 없음! (SDA/SCL/전원 확인)");
  delay(2000);
}