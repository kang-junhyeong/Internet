// ============================================================
// CH07 / 패턴 D — 255,0,128 입력으로 RGB 밝기 제어
// [키워드] RGB PWM, 콤마, 0~255
// [동작] 입력 → 콤마 파싱 → 범위 제한 → PWM
// [배선] RGB D7/D8/D0(저항), 공통 GND
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [주의] 서보 D7과 RGB R=D7 충돌. 서보+RGB 동시 사용 시 RGB R 핀 변경 필요
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / New line
// 조작: "R,G,B" 형식으로 입력 (예: 255,0,128)
// 결과: RGB LED PWM 밝기 변화
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: rLedPin, gLedPin, bLedPin
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); analogWriteRange(255); pinMode 3개; 초기값 0
// LOOP: 입력 → 콤마 파싱 → 범위 제한 → PWM
// [수정] 입력 형식/PWM 범위/핀 변경. LCD와 D1/D2 충돌.
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define rLedPin / gLedPin / bLedPin
// PWM 범위 변경      → analogWriteRange(255) 인자 및 constrain 상한 수정
// 구분자 변경        → loop 내 input.indexOf(',') 인자 수정
// [주의] bLedPin=16(D0)은 analogWrite 불가 → 이 패턴에서는 bLedPin에 analogWrite 호출 주의
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [시험 수정 구간] =====

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
// [주의] 서보 D7과 RGB R=D7 충돌. 서보+RGB 동시 사용 시 RGB R 핀 변경 필요
#define rLedPin 13  // [수정] D7(GPIO13) — 서보와 충돌 주의
#define gLedPin 15  // [수정] D8(GPIO15)
#define bLedPin 16  // [수정] D0(GPIO16) — analogWrite 불가, digitalWrite만 가능
// ===== [수정 구간 끝] =====


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  analogWriteRange(255);  // [수정] 0~255 범위로 설정 (변경 시 constrain 상한도 수정)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  analogWrite(rLedPin, 0);
  analogWrite(gLedPin, 0);
  analogWrite(bLedPin, 0);
  Serial.println("R,G,B 입력 (0~255, 콤마 구분). 예: 255,0,128");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    // [예시] "255,0,128\n" 입력 → R=255, G=0, B=128
    String input = Serial.readStringUntil('\n');
    input.trim();

    // "255,0,128" 콤마 파싱
    int c1 = input.indexOf(',');
    int c2 = input.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) {
      Serial.println("형식 오류: R,G,B 로 입력하세요");
      return;
    }
    int r = input.substring(0, c1).toInt();
    int g = input.substring(c1 + 1, c2).toInt();
    int b = input.substring(c2 + 1).toInt();

    // 범위 클리핑 (0~255)
    r = constrain(r, 0, 255);
    g = constrain(g, 0, 255);
    b = constrain(b, 0, 255);

    analogWrite(rLedPin, r);
    analogWrite(gLedPin, g);
    analogWrite(bLedPin, b);
    Serial.println("RGB 설정 → R:" + String(r) + " G:" + String(g) + " B:" + String(b));
  }
}
