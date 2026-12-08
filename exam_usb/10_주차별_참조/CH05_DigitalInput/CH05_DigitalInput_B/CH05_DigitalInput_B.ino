// ============================================================
// CH05 / 패턴 B — 움직임 감지 시 LED ON
// [키워드] PIR, 움직임, LED
// [동작] digitalRead → HIGH 여부 → LED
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
// GLOBAL: pirPin, ledPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(pirPin, INPUT); pinMode(ledPin, OUTPUT)
// LOOP: digitalRead → HIGH 여부 → LED
// [수정] 감지 논리/핀 변경. LoRa 결합 시 D5 충돌.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define pirPin / ledPin
// 감지 논리 반전     → pirState == HIGH → pirState == LOW 로 변경
// 대기 시간 변경     → delay(2000) 수정 (인터럽트 방식은 CH08 B)
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define pirPin  2   // [수정] D4(GPIO2) — PIR (HIGH=감지)
// [주의] D4(GPIO2) = 온보드 LED와 공유 핀
#define ledPin 14   // [수정] D5(GPIO14) — 외부 LED (HIGH=켜짐)


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 입력/출력 핀 초기화
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("PIR 대기 중...");
}


// ===== [5. LOOP] =====
void loop() {
  int pirState = digitalRead(pirPin);
  // [수정] 감지=HIGH. 센서 출력이 반전이면 == LOW 로 변경
  if (pirState == HIGH) {
    digitalWrite(ledPin, HIGH);
    Serial.println("움직임 감지! LED ON");
  } else {
    digitalWrite(ledPin, LOW);
    // Serial.println("대기 중...");
  }
  delay(100);
}
