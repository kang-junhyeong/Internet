// ============================================================
// [코드명] CH04_LED_RGB
// [패턴] 통합 참조본 — RGB 색상 선택 (패턴 A 활성)
// [키워드] RGB, 색 선택, millis, LED ON/OFF, MQTT
// [동작] 시리얼 입력 → toInt → RGBLED_Display
// [물리적 배선 — RGB LED 5mm 공통음극]
//   가장 긴 다리(공통음극) → GND
//   R 양극 → 220Ω → D7(GPIO13)
//   G 양극 → 220Ω → D8(GPIO15)
//   B 양극 → 220Ω → D0(GPIO16)
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: RGB 색 선택  → CH04_LED_RGB_A/CH04_LED_RGB_A.ino
//   B: LED ON/OFF   → CH04_LED_RGB_B/CH04_LED_RGB_B.ino
//   C: MQTT+RGB     → CH04_LED_RGB_C/CH04_LED_RGB_C.ino
//   D: millis 블링크 → CH04_LED_RGB_D/CH04_LED_RGB_D.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// [주의] D0(GPIO16) B 채널 — analogWrite 불가, digitalWrite만 사용
// ============================================================

// ===== [2. GLOBAL] =====
#define rLedPin 13  // R — D7 (GPIO13)
#define gLedPin 15  // G — D8 (GPIO15)
#define bLedPin 16  // B — D0 (GPIO16)

// ===== [3. FUNCTION] =====
// [공통] RGB LED 색상 출력
// 입력: Num — 0=끄기, 1=빨강, 2=초록, 3=파랑, 4=흰색
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    case 4:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
      break;
    default:
      Serial.println("0~4 사이 숫자를 입력하세요");
      break;
  }
}

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0); // 초기: 모두 끄기
  Serial.println("시리얼 RGB 제어 준비 완료");
  Serial.println("명령: 0=끄기 1=빨강 2=초록 3=파랑 4=백색");
}

// ===== [5. LOOP] =====
void loop() {
  if (Serial.available() > 0) {
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim();
    int cmd = inputStr.toInt();
    RGBLED_Display(cmd);
  }
}
