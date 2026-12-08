// ============================================================
// CH04 / 패턴 B — 문자 명령으로 외부 LED 제어
// [키워드] LED ON, LED OFF, 외부 LED
// [동작] 입력 → 명령 비교 → digitalWrite
// [배선] LED D5-저항-GND
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / New line
// 조작: "LED ON" 또는 "LED OFF" 입력
// 결과: D5 LED ON/OFF
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW)
// LOOP: 입력 → 명령 비교 → digitalWrite
// [수정] 명령 문자열과 핀 변경. LoRa 결합 시 D5 대신 빈 핀 사용.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define ledPin
// 명령 문자열 변경   → loop 내 cmd == "LED ON" / "LED OFF" 비교 수정
// 출력 메시지 변경   → Serial.println("LED 켜짐") 등 수정
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define ledPin 14  // [수정] D5(GPIO14) — 외부 LED


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 출력 핀 초기화
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("LED ON / LED OFF 입력");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available() > 0) {
    // [예시] "LED ON\n" 입력 → trim() → "LED ON" → HIGH
    String cmd = Serial.readStringUntil('\n');
    cmd.trim(); // \r 등 제거
    if (cmd == "LED ON") {
      digitalWrite(ledPin, HIGH);
      Serial.println("LED 켜짐");
    } else if (cmd == "LED OFF") {
      digitalWrite(ledPin, LOW);
      Serial.println("LED 꺼짐");
    } else {
      Serial.println("알 수 없는 명령: " + cmd);
    }
  }
}
