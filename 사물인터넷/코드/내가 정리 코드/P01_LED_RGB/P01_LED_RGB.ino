// [전역] (I2C/LoRa와 겹치면 핀 번호만 우회핀 D8=15, D7=13, D0=16 등으로 변경)
const int ledPin  = 14;  // D5 외부 LED (정논리: HIGH=ON)
const int rLedPin = 5;   // D1 RGB-R (캐소드 공통형: 정논리)
const int gLedPin = 4;   // D2 RGB-G
const int bLedPin = 0;   // D3 RGB-B

// [함수] RGB 직접 제어 (1=ON, 0=OFF)
void setRGB(bool r, bool g, bool b) {
  digitalWrite(rLedPin, r ? HIGH : LOW);
  digitalWrite(gLedPin, g ? HIGH : LOW);
  digitalWrite(bLedPin, b ? HIGH : LOW);
}

// [함수] 번호로 색 표시 (0:끄기, 1:빨강, 2:초록, 3:파랑, 4:노랑, 5:백색)
void RGBLED_Display(int num) {
  switch (num) {
    case 0: setRGB(0, 0, 0); Serial.println("LED 끄기"); break;
    case 1: setRGB(1, 0, 0); Serial.println("빨간색");   break;
    case 2: setRGB(0, 1, 0); Serial.println("초록색");   break;
    case 3: setRGB(0, 0, 1); Serial.println("파란색");   break;
    case 4: setRGB(1, 1, 0); Serial.println("노란색");   break;
    case 5: setRGB(1, 1, 1); Serial.println("백색");     break;
  }
}

// [setup]
pinMode(LED_BUILTIN, OUTPUT);
digitalWrite(LED_BUILTIN, HIGH);  // 내장 LED(D4) 끄기 (부논리: LOW=ON)
pinMode(ledPin, OUTPUT);  digitalWrite(ledPin, LOW);
pinMode(rLedPin, OUTPUT); pinMode(gLedPin, OUTPUT); pinMode(bLedPin, OUTPUT);
setRGB(0, 0, 0);