// ============================================================
// CH12 / 패턴 A — 시리얼 프레임 파싱 후 출력 제어
// [키워드] UART 프레임, @CMD#VAL!, LED, RGB
// [동작] 문자 수집 → 종료문자 → CMD/VAL → processFrame
// [배선] LED D5, RGB R=D7 G=D8 B=D0(저항), 공통 GND; USB만
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: ledPin, PIN_R, PIN_G, PIN_B, frameStr, catchFrame
// FUNCTION: processFrame
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT)
// LOOP: 문자 수집 → 종료문자 → CMD/VAL → processFrame (해당 조건문과 처리 부분 복사).
// [수정] 입력 프레임/명령 분기 변경. USB만 사용하므로 SoftwareSerial 초기화 불필요.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define ledPin 14 // D5 — 외부 LED
#define PIN_R 13  // D7 (GPIO13)
#define PIN_G 15  // D8 (GPIO15)
#define PIN_B 16  // D0 (GPIO16)
String frameStr  = "";
bool   catchFrame = false;


// ===== [3. FUNCTION] =====
void processFrame(String cmd, String val) {
  Serial.println("CMD=" + cmd + " VAL=" + val);
  // ===== [시험 수정 구간: 명령 분기] =====
  if (cmd == "LED") {
    if (val == "1") {
      digitalWrite(ledPin, HIGH);
      Serial.println("→ LED ON");
    } else if (val == "0") {
      digitalWrite(ledPin, LOW);
      Serial.println("→ LED OFF");
    }
  } else if (cmd == "RGB") {
    // VAL = "RRRGGGSBB" 각 3자리 (예: "255000128")
    if (val.length() >= 9) {
      int r = val.substring(0, 3).toInt();
      int g = val.substring(3, 6).toInt();
      int b = val.substring(6, 9).toInt();
      analogWrite(PIN_R, r);
      analogWrite(PIN_G, g);
      analogWrite(PIN_B, b);
      Serial.println("→ RGB R=" + String(r) + " G=" + String(g) + " B=" + String(b));
    } else {
      Serial.println("RGB 형식 오류 (9자리 필요)");
    }
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW);
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  Serial.println("UART 프레임 파싱 준비");
  Serial.println("입력 형식: @LED#1! / @LED#0! / @RGB#255000000!");
}


// ===== [5. LOOP] =====
void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch != '!') {
      frameStr += ch;
    } else {
      catchFrame = true;
    }
  }

  if (catchFrame) {
    int atIdx   = frameStr.indexOf('@');
    int hashIdx = frameStr.indexOf('#');
    if (atIdx >= 0 && hashIdx > atIdx) {
      String cmd = frameStr.substring(atIdx + 1, hashIdx);
      String val = frameStr.substring(hashIdx + 1);
      processFrame(cmd, val);
    } else {
      Serial.println("프레임 오류: " + frameStr);
    }
    catchFrame = false;
    frameStr   = "";
  }
}
