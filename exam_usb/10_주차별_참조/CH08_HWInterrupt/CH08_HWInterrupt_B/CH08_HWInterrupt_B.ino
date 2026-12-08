// ============================================================
// CH08 / 패턴 B — 감지하면 LED 2초 ON
// [키워드] PIR, RISING, 인터럽트
// [동작] ISR 플래그 → loop LED 켜기 → 끄기
// [배선] PIR OUT D4, LED D5-저항-GND
// [물리적 배선 — PIR 모션 센서]
// 모듈 기판 핀 레이블 기준:
//   VCC → 5V (또는 3.3V, 모듈 스펙 확인)
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 감지=HIGH, 미감지=LOW
// [물리적 배선 — 단색 LED (5mm)]
// 긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
// LED 본체 가장자리 중 평평한 면 쪽이 음극
//   양극(긴 다리)  → 220Ω 저항 → D5(GPIO14)
//   음극(짧은 다리) → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: PIR 센서(D4) 앞에서 움직임 발생
// 결과: D5 LED ON → 2초 후 OFF, 시리얼에 "움직임 감지!" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: pirPin, ledPin, motionFlag
// FUNCTION: detectMotion (IRAM_ATTR ISR)
// SETUP: Serial.begin(115200); pinMode 2개; attachInterrupt(RISING)
// LOOP: ISR 플래그 → loop LED 켜기 → 끄기
// [수정] delay와 에지 변경. ISR 내 출력/통신 금지.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define pirPin / ledPin
// 에지 방향 변경     → attachInterrupt() 의 RISING → FALLING/CHANGE
// 켜짐 유지 시간 변경 → loop 내 delay(2000) 수정
// [주의] ISR 함수는 IRAM_ATTR 필수, delay/Serial 사용 금지
// [주의] ISR 내 변수는 volatile 선언 필수
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // [수정] D4(GPIO2) — PIR (HIGH=감지)
#define ledPin 14   // [수정] D5(GPIO14) — 외부 LED

// [주의] ISR과 loop 공유 변수는 volatile 필수
volatile bool motionFlag = false;

void IRAM_ATTR detectMotion(void);


// ===== [3. FUNCTION] =====
// [역할] PIR 상승에지 ISR — 플래그 세트만 (처리는 loop에서)
// [주의] ISR 안에서 Serial/delay 금지
void IRAM_ATTR detectMotion(void) {
  motionFlag = true;  // 플래그만 세트 → loop에서 처리
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 입력/출력 핀 초기화
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // [수정] 에지 조건: RISING(상승=감지시작), FALLING(하강), CHANGE
  attachInterrupt(digitalPinToInterrupt(pirPin), detectMotion, RISING);
  Serial.println("PIR 인터럽트 준비. 움직임 대기...");
}


// ===== [5. LOOP] =====
void loop() {
  if (motionFlag) {
    motionFlag = false;              // 플래그 클리어
    Serial.println("움직임 감지!");
    digitalWrite(ledPin, HIGH);
    delay(2000);                     // [수정] 2초 켜두기
    digitalWrite(ledPin, LOW);
    Serial.println("LED OFF");
  }
}
