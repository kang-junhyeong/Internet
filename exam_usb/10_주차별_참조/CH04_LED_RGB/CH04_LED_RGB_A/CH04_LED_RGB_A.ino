// ================================================================
// 코드명   : CH04_LED_RGB_A
// 용도     : 시리얼 숫자 명령 0~4 → RGB LED 색상 제어
//             0=끄기 1=빨강 2=초록 3=파랑 4=백색
// 원본     : CH04_LED_RGB.ino 패턴 A
// 수정할곳 : RGB 핀 (#define), LoRa+LCD 조합 시 R=D7/G=D8/B=D3
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: RGB LED 색상 제어]
// 시험 키워드: "RGB", "RGBLED_Display", "빨강/초록/파랑", "LED 색상"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   #define rLedPin 5  // D1 — [수정] LoRa+LCD: 13(D7)
//               #define gLedPin 4  // D2 — [수정] LoRa+LCD: 15(D8)
//               #define bLedPin 0  // D3 — 주의: 부팅 스트래핑 HIGH
// [3. FUNCTION] void RGBLED_Display(int Num) — switch/case 0~4
//               [결합] CH05·CH08·CH14 등에서 그대로 복사 사용
// [4. SETUP]    pinMode(r/g/b, OUTPUT); RGBLED_Display(0);
// [5. LOOP]     input = readStringUntil('\n').trim(); RGBLED_Display(toInt());
//
// [수정 예시] LoRa 수신 명령으로 색 변경:
//   if (rx == "RED") RGBLED_Display(1);
//   else if (rx == "GREEN") RGBLED_Display(2);
//   else if (rx == "BLUE") RGBLED_Display(3);
// [주의] LoRa(D5/D6)+LCD(D1/D2) 함께 사용 시 RGB 핀:
//   R=D7(GPIO13), G=D8(GPIO15), B=D3(GPIO0) — 과제 14주 구성
// ============================================================

// ===== [시험 수정 구간] =====
#define rLedPin 5   // R — D1 (GPIO5) — [수정] LoRa+LCD 조합: 13(D7)
#define gLedPin 4   // G — D2 (GPIO4) — [수정] LoRa+LCD 조합: 15(D8)
#define bLedPin 0   // B — D3 (GPIO0)
// ===== [수정 구간 끝] =====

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

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0); // 초기: 모두 끄기
  Serial.println("시리얼 RGB 제어 준비 완료");
  Serial.println("명령: 0=끄기 1=빨강 2=초록 3=파랑 4=백색");
}

void loop() {
  if (Serial.available() > 0) {
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim();
    int cmd = inputStr.toInt();
    RGBLED_Display(cmd);
  }
}
