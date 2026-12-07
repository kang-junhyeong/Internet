// [전역]
unsigned long lastTime = 0;
const unsigned long INTERVAL = 2000;  // 2초

// [loop]
if (millis() - lastTime >= INTERVAL) {
  lastTime = millis();
  // ★ 2초마다 실행할 코드 (센서 읽기, LoRa 전송 등) ★
}