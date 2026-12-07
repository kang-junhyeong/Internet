// ===== [게이트웨이(송신 측)에 추가] =====
// [전역]
int touchCount = 0;

// [loop - LoRa 수신 처리 안]
if (rxData == "reset") {
  touchCount = 0;
  Serial.println("카운트 초기화: 0");
}

// [loop - 터치 눌림(HIGH->LOW) 안]
touchCount++;
loraSend(String(touchCount));


// ===== [엔드노드(수신 측)에 추가] =====
// [loop - LoRa 수신 처리 안]
int count = rxData.toInt();
RGBLED_Display(count % 4);  // 0:끄기, 1:R, 2:G, 3:B
lcdPrintLine(0, "Count / RGB");
lcdPrintLine(1, rxData);

// [loop - PC 시리얼 입력 안]
if (pcCmd == "reset") {
  RGBLED_Display(0);
  lcdPrintLine(1, "0");
  loraSend("reset");
}