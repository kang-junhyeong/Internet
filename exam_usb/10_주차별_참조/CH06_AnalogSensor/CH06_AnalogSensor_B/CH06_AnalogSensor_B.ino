// ============================================================
// CH06 / 패턴 B — 아날로그 값을 전압과 온도로 환산
// [키워드] TMP36, A0, 온도
// [동작] analogRead → 전압 → 온도 → 출력
// [배선] TMP36 OUT A0, VCC 3.3V, GND
// [물리적 배선 — TMP36]
// 평평한 면이 나를 바라보고 다리가 아래로 향하도록 놓을 때, 왼쪽부터:
//   1번(+Vs)  → 3.3V
//   2번(Vout) → A0
//   3번(GND)  → GND
// [주의] NodeMCU 보드 ADC는 내부 분압기(220kΩ/100kΩ) 포함 → 3.3V 직접 연결 가능
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 1초마다 자동 측정)
// 결과: 시리얼에 "온도: XX.X °C" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: 추가 없음
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200)
// LOOP: analogRead → 전압 → 온도 → 출력
// [수정] 기준전압은 보드 A0 입력 범위 확인. 온도식 유지.
// [시험 조건 변경 → 수정 위치]
// 기준전압 변경      → raw * (3.3 / 1023.0) 에서 3.3 수정
// 온도 변환식 변경   → tempC = (voltage - 0.5) * 100.0 수정
// 출력 주기 변경     → delay(1000) 수정
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
// 추가 없음

// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial.println("TMP36 온도 센서 시작");
}


// ===== [5. LOOP] =====
void loop() {
  int   raw     = analogRead(A0);                 // [예시] 0 ~ 1023
  float voltage = raw * 3.3 / 1023.0;            // [예시] 512 → 1.65V
  float tempC   = (voltage - 0.5) * 100.0;       // TMP36 변환식. [예시] 0.75V → 25°C
  // [주의] tempC = (voltage - 0.5) * 100 과 voltage * 100 - 50 은 동일 식

  Serial.print("ADC raw: "); Serial.print(raw);
  Serial.print("  전압: "); Serial.print(voltage, 3); Serial.print(" V");
  Serial.print("  온도: "); Serial.print(tempC, 1);  Serial.println(" °C");

  delay(1000);
}
