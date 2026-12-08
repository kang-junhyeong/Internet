// ============================================================
// CH04 / 패턴 D — 2초마다 외부/온보드 LED 반전
// [키워드] millis, 블링크, 주기
// [동작] 시간 확인 → 상태 반전 → 출력
// [배선] 외부 LED D5-저항-GND, 온보드 D4
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 자동 동작)
// 결과: D5 외부LED + D4 온보드LED 2초마다 반전
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: extLedPin, builtinLed, prevMillis, interval, ledState
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode 2개; 초기값 설정
// LOOP: 시간 확인 → 상태 반전 → 출력
// [수정] interval 변경. 온보드 LED는 부논리.
// [시험 조건 변경 → 수정 위치]
// 주기 변경          → interval 변수 (밀리초 단위)
// 핀 번호 변경       → extLedPin / builtinLed #define
// [주의] D4(GPIO2) = 온보드 LED 핀. 부논리(LOW=켜짐)
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define extLedPin 14  // [수정] D5(GPIO14) — 외부 LED (양논리)
#define builtinLed 2  // D4(GPIO2) — 온보드 LED (부논리)

unsigned long prevMillis = 0;
const long    interval   = 2000; // [수정] 주기(ms). 2초 = 2000
bool          ledState   = false;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 출력 핀 초기화
  pinMode(extLedPin, OUTPUT);
  pinMode(builtinLed, OUTPUT);
  digitalWrite(extLedPin, LOW);
  digitalWrite(builtinLed, HIGH); // [주의] 부논리 — HIGH=꺼짐 초기값
}


// ===== [5. LOOP] =====
void loop() {
  unsigned long now = millis();
  if (now - prevMillis >= interval) {
    prevMillis = now;
    ledState = !ledState;
    // [공통] 외부 LED: 양논리 / 온보드 LED: 부논리 반전
    digitalWrite(extLedPin, ledState ? HIGH : LOW);
    digitalWrite(builtinLed, ledState ? LOW : HIGH); // 부논리 반전
    Serial.println(ledState ? "LED ON" : "LED OFF");
  }
  // ← 여기서 다른 작업(센서 읽기 등) 병행 가능
}
