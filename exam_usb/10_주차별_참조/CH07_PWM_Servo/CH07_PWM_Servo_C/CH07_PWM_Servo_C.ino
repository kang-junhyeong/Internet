// ============================================================
// CH07 / 패턴 C — ADC 값에 따라 LED 밝기 조절
// [키워드] PWM, 밝기, 가변저항
// [동작] ADC → analogWrite
// [배선] 가변저항 A0, LED D5-저항-GND
// [물리적 배선 — 가변저항 (3핀)]
// 노브가 위를 향하고 단자가 나를 바라볼 때, 왼쪽부터:
//   왼쪽 단자          → 3.3V
//   가운데 단자(와이퍼) → A0
//   오른쪽 단자        → GND
// [주의] NodeMCU 보드 ADC는 내부 분압기 포함 → 3.3V 직접 연결 가능
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 가변저항 돌리면 LED 밝기 변화
// 결과: D5 LED 밝기 0~최대 변화, 시리얼에 ADC 값 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); analogWriteRange(1023); pinMode(ledPin, OUTPUT)
// LOOP: ADC → analogWrite
// [수정] PWM 범위 명시; LoRa 결합 시 D5 변경.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → const int ledPin 수정
// PWM 범위 변경      → analogWriteRange(1023) 인자 수정 (1023 또는 255)
// [주의] D0(GPIO16)은 analogWrite 불가 → analogWriteRange 의미 없음
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [시험 수정 구간] =====

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
const int ledPin = 14;  // [수정] D5(GPIO14) — 외부 LED
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);  // [공통] 코어 버전 무관하게 0~1023 고정
  pinMode(ledPin, OUTPUT);
  Serial.println("가변저항 → LED 밝기 조절 시작");
}


// ===== [5. LOOP] =====
void loop() {
  int raw = analogRead(A0);  // [예시] 0 ~ 1023 반환. 1023이면 최대 밝기
  analogWrite(ledPin, raw);  // 밝기 출력 (0=꺼짐, 1023=최대)
  Serial.println("ADC: " + String(raw));
  delay(50);
}
