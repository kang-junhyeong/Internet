// ============================================================
// CH15 / 패턴 B — 정해진 시간 자고 다시 깨어남
// [키워드] Deep Sleep, 타이머, 재부팅
// [동작] setup 출력 → deepSleep → 리셋
// [배선] D0→RST, USB
// [물리적 배선 — Deep Sleep 시간 깨우기 배선]
//   D0(GPIO16) → RST 핀  (업로드 후 연결; 업로드 중에는 반드시 분리)
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: 추가 없음 (공통 선언만 사용하거나 지역변수 사용)
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); analogRead(A0); Serial.flush(); ESP.deepSleep(10000000)
// LOOP: setup 출력 → deepSleep → 리셋 (해당 조건문과 처리 부분 복사).
// [수정] 시간(µs) 변경. loop는 비어 있음.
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
  delay(100);
  Serial.println("\n--- 웨이크업 ---");

  // ===== [시험 수정 구간] =====
  // TMP36 온도 1회 측정
  int   raw     = analogRead(A0);
  float voltage = raw * 3.3 / 1023.0;
  float tempC   = (voltage - 0.5) * 100.0;
  Serial.print("온도: "); Serial.print(tempC, 1); Serial.println(" °C");

  // 여기에 추가 작업 (센서 전송 등) 가능
  // ===== [수정 구간 끝] =====

  Serial.println("→ deepSleep 10초");
  Serial.flush();
  ESP.deepSleep(10000000);  // 10초
}


// ===== [5. LOOP] =====
void loop() {}
