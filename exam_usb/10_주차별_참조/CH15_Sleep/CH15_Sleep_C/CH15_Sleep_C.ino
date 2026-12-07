// ============================================================
// CH15 / 패턴 C — 무기한 수면 후 외부 리셋으로 깨움
// [키워드] Deep Sleep, 외부 깨움, 버튼
// [동작] setup LED → deepSleep(0) → 외부 RST
// [배선] LED D5-저항-GND; RST를 GND로 순간 당기는 버튼
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [물리적 배선 — 외부 리셋 버튼 (Deep Sleep 외부 깨우기)]
//   버튼 한쪽 → RST 핀
//   버튼 다른 쪽 → GND
//   (순간 눌렀다 떼면 RST가 LOW→HIGH가 되어 재부팅)
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, HIGH); digitalWrite(ledPin, LOW); Serial.flush(); ESP.deepSleep(0)
// LOOP: setup LED → deepSleep(0) → 외부 RST (해당 조건문과 처리 부분 복사).
// [수정] D0→RST 시간 깨움 배선과 구분; LED 핀/출력 변경.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define ledPin 14  // D5


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 터치로 깨어남 ---");

  // ===== [시험 수정 구간] =====
  // 깨어난 후 수행할 작업
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);  // LED ON
  delay(2000);                 // 2초 켜 있다가
  digitalWrite(ledPin, LOW);   // LED OFF
  Serial.println("작업 완료. 무한 deepSleep. 터치스위치로 깨우세요.");
  // ===== [수정 구간 끝] =====

  Serial.flush();
  ESP.deepSleep(0);  // 무한 수면 (터치스위치 RST로만 깨남)
}


// ===== [5. LOOP] =====
void loop() {}
