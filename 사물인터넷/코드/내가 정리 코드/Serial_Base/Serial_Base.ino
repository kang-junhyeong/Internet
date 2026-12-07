String inputStr = "";
volatile boolean catchFrame = false;

void setup() {
  Serial.begin(115200);
  Serial.println("Serial Ready !!");
}

// 방법 A: loop() 폴링 방식 (가장 안정적, 추천)
void loop() {
  if (Serial.available()) {
    inputStr = Serial.readStringUntil('\n');
    inputStr.trim();  // '\r', 공백 자동 제거

    Serial.println("입력: " + inputStr);

    if (inputStr == "1") {
      // 명령 1 처리
    } else if (inputStr == "2") {
      // 명령 2 처리
    }
  }
}

/* --- 방법 B: serialEvent() 방식이 문제에 명시된 경우 위 loop() 대신 아래 사용 ---
void loop() {
  if (catchFrame) {
    catchFrame = false;
    inputStr.trim();
    Serial.println("입력: " + inputStr);
    // 명령 처리
  }
}

void serialEvent() {
  inputStr = Serial.readStringUntil('\n');
  catchFrame = true;
}
*/