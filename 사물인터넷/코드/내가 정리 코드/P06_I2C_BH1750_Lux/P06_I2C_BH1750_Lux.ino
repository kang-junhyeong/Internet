// [전역]
#include <Wire.h>
const byte lightAddr = 0x23;  // ADD=LOW(0x23), ADD=HIGH(0x5C)
const byte lightCmd  = 0x10;  // Continuously H-resolution mode

// [setup]
Wire.begin();

// [함수] 조도(lux) 반환 함수
float readLux() {
  Wire.beginTransmission(lightAddr);
  Wire.write(lightCmd);
  Wire.endTransmission();

  Wire.requestFrom(lightAddr, (byte)2);
  unsigned long t0 = millis();
  while (Wire.available() < 2) {
    if (millis() - t0 > 200) return -1;  // 무한대기 방지 타임아웃
  }
  byte b1 = Wire.read();
  byte b2 = Wire.read();
  return (b1 * 256 + b2) / 1.2;
}