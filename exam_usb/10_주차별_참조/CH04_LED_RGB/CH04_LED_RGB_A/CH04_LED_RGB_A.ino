// ============================================================
// CH04 / 패턴 A — 시리얼 숫자에 따라 RGB 색 선택
// [키워드] RGB, 0~4, 색 선택
// [동작] 입력 → toInt → RGBLED_Display
// [배선] RGB R=D7 G=D8 B=D0(저항), 공통 GND
// [물리적 배선 — RGB LED 5mm 공통음극]
// 다리 4개 중 가장 긴 다리 = 공통 음극(GND)
// 가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):
//   1번(R 양극)          → 220Ω 저항 → D7(GPIO13)
//   2번(GND, 가장 긴 다리) → GND
//   3번(G 양극)          → 220Ω 저항 → D8(GPIO15)
//   4번(B 양극)          → 220Ω 저항 → D0(GPIO16)
// [주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / New line
// 조작: 숫자 입력 (0=꺼짐, 1=빨강, 2=초록, 3=파랑, 4=흰색)
// 결과: RGB LED 색상 변경, 시리얼에 색 이름 출력
// [공통] 없음 — 아래 코드만 사용 (RGB_Common.h 인라인화 완료)
// [구성] INCLUDE: 추가 없음
// GLOBAL: rLedPin, gLedPin, bLedPin
// FUNCTION: RGBLED_Display
// SETUP: Serial.begin(115200); pinMode 3개; RGBLED_Display(0)
// LOOP: 입력 → toInt → RGBLED_Display
// [수정] 색상 switch 매핑 변경, 핀 변경은 상단 #define 수정
// [시험 조건 변경 → 수정 위치]
// 핀 번호 변경       → 상단 #define rLedPin / gLedPin / bLedPin
// 색 매핑 변경       → RGBLED_Display 내 switch-case
// 조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
// [수정] 색상 핀 변경 시 여기만 수정
#define rLedPin 13 // [수정] R → D7(GPIO13)
#define gLedPin 15 // [수정] G → D8(GPIO15)
#define bLedPin 16 // [수정] B → D0(GPIO16)
// [주의] bLedPin=16(D0)은 analogWrite 불가 → digitalWrite만 사용


// ===== [3. FUNCTION] =====
// [역할] 번호(0~4)에 따라 RGB LED 색 출력
// [입력] Num: 0=끄기 1=빨강 2=초록 3=파랑 4=백색
// [주의] 공통음극(COMMON_CATHODE): HIGH=켜짐, LOW=꺼짐
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3:
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    case 4:
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
      break;
    default:
      Serial.println("0~4 사이 숫자를 입력하세요");
      break;
  }
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  // [공통] 출력 핀 초기화
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0); // 초기: 모두 끄기
  Serial.println("시리얼 RGB 제어 준비 완료");
  Serial.println("명령: 0=끄기 1=빨강 2=초록 3=파랑 4=백색");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available() > 0) {
    // [예시] 입력 "1\n" → trim() → "1" → toInt() → 1 → 빨강
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim(); // \r 등 제거
    int cmd = inputStr.toInt();
    RGBLED_Display(cmd);
  }
}
