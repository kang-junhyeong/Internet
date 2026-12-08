// ============================================================
// CH05 / 패턴 C — 붙음/떨어짐을 시리얼에 표시
// [키워드] 자석 스위치, 상태 변화
// [동작] 읽기 → 에지 비교 → 출력 → 이전값 저장
// [배선] 자석 스위치 신호 D5, GND; 모듈 전원 확인
// [물리적 배선 — 자석 스위치]
// 모듈형: 기판 레이블 기준 VCC/GND/OUT
//   VCC → 3.3V  GND → GND  OUT → D5(GPIO14)
// 단품 스위치: 극성 없음
//   한쪽 → D5(GPIO14), INPUT_PULLUP 모드  |  다른 쪽 → GND
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 자석 스위치(D5) 붙이거나 떼기
// 결과: 시리얼에 "붙음" / "떨어짐" 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: magnetPin, lastMagnet, currentMagnet
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); pinMode(magnetPin, INPUT)
// LOOP: 읽기 → 에지 비교 → 출력 → 이전값 저장
// [수정] 에지 조건/메시지 변경. 입력 회로에 맞게 pull-up 확인.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define magnetPin
// 에지 방향 변경     → loop 내 lastMagnet == HIGH && currentMagnet == LOW 조건 수정
// 출력 메시지 변경   → Serial.println("자석 붙음") 등 수정
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
#define magnetPin 14  // [수정] D5(GPIO14) — 자석스위치

boolean lastMagnet    = HIGH; // 이전 상태 (평상시 HIGH)
boolean currentMagnet = HIGH;


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 입력 핀 초기화
  pinMode(magnetPin, INPUT);
  Serial.println("자석스위치 모니터링 시작");
}


// ===== [5. LOOP] =====
void loop() {
  currentMagnet = digitalRead(magnetPin);

  // [수정] 하강 에지: HIGH→LOW = 붙음(닫힘). 반전 센서는 조건 교체
  if (lastMagnet == HIGH && currentMagnet == LOW) {
    Serial.println("자석 붙음 (닫힘)");
  } else if (lastMagnet == LOW && currentMagnet == HIGH) {
    Serial.println("자석 떨어짐 (열림)");
  }

  lastMagnet = currentMagnet;
  delay(50);
}
